// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/string-escape-analysis-reducer.h"

#include <utility>

#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

void StringEscapeAnalyzer::Run() {
  for (uint32_t processed = graph_.block_count(); processed > 0; --processed) {
    BlockIndex block_index = static_cast<BlockIndex>(processed - 1);

    const Block& block = graph_.Get(block_index);
    ProcessBlock(block);
  }

  // Because of loop phis, some StringConcat could now be escaping even though
  // they weren't escaping on first use.
  ReprocessStringConcats();

  // Now that we know for a fact which StringConcat will be elided, we can
  // compute which FrameStates will need to be reconstructed in the reducer.
  ComputeFrameStatesToReconstruct();
}

void StringEscapeAnalyzer::ProcessBlock(const Block& block) {
  for (V<Any> index : base::Reversed(graph_.OperationIndices(block))) {
    const Operation& op = graph_.Get(index);
    switch (op.opcode) {
      case Opcode::kFrameState:
        // FrameState uses are not considered as escaping.
        max_frame_state_input_count_ =
            std::max<uint32_t>(max_frame_state_input_count_, op.input_count);
        if (op.Cast<FrameStateOp>().inlined) {
          // The parent frame state might contain a StringConcat.
          maybe_to_reconstruct_frame_states_.push_back(
              V<FrameState>::Cast(index));
        }
        for (V<Any> input_idx : op.inputs()) {
          if (graph_.Get(input_idx).Is<StringConcatOp>()) {
            // This FrameState has a StringConcat as input, so we might need to
            // recreate it in the reducer.
            maybe_to_reconstruct_frame_states_.push_back(
                V<FrameState>::Cast(index));
            break;
          }
        }
        break;
      case Opcode::kStringConcat:
        // The inputs of a StringConcat are only escaping if the StringConcat
        // itself is already escaping itself.
        if (IsEscaping(index)) {
          MarkAllInputsAsEscaping(op);
        } else {
          maybe_non_escaping_string_concats_.push_back(V<String>::Cast(index));
        }
        break;
      case Opcode::kStringLength:
        // The first input to StringConcat is the length of the result, which
        // means that StringLength won't prevent eliding StringConcat:
        // StringLength(StringConcat(len, left, rigth)) == len
        break;
      default:
        // By default, all uses are considered as escaping their inputs.
        MarkAllInputsAsEscaping(op);
    }
  }
}

void StringEscapeAnalyzer::MarkAllInputsAsEscaping(const Operation& op) {
  for (V<Any> input : op.inputs()) {
    if (!graph_.Get(input).Is<FrameStateOp>()) {
      MarkAsEscaping(input);
    }
  }
}

void StringEscapeAnalyzer::RecursivelyMarkAllStringConcatInputsAsEscaping(
    const StringConcatOp* concat) {
  base::SmallVector<const StringConcatOp*, 16> to_mark;
  to_mark.push_back(concat);

  while (!to_mark.empty()) {
    const StringConcatOp* curr = to_mark.back();
    to_mark.pop_back();

    for (V<Any> input_index : curr->inputs()) {
      const Operation& input = graph_.Get(input_index);
      if (input.Is<StringConcatOp>() && !IsEscaping(input_index)) {
        MarkAsEscaping(input_index);
        to_mark.push_back(&input.Cast<StringConcatOp>());
      }
    }
  }
}

void StringEscapeAnalyzer::ReprocessStringConcats() {
  constexpr uint32_t kMaxOpInputCount = std::numeric_limits<
      decltype(std::declval<Operation>().input_count)>::max();
  if (maybe_non_escaping_string_concats_.size() + max_frame_state_input_count_ >
      kMaxOpInputCount) {
    // There is a risk that in order to elide some StringConcat, we end up
    // needing more inputs for a FrameState than the maximum number of possible
    // inputs. Note that this is a bit of an overapproximation, but it should
    // still happen very rarely since it would require a huge function with
    // thousand of local variables and/or parameters. When this happens, we mark
    // all operations as "escaping", so that the reducer doesn't try to elide
    // anything.
    for (V<String> index : maybe_non_escaping_string_concats_) {
      MarkAsEscaping(index);
    }
  }

  for (V<String> index : maybe_non_escaping_string_concats_) {
    if (IsEscaping(index)) {
      RecursivelyMarkAllStringConcatInputsAsEscaping(
          &graph_.Get(index).Cast<StringConcatOp>());
    }
  }
}

void StringEscapeAnalyzer::ComputeFrameStatesToReconstruct() {
  // Note that we need to iterate FrameStates forward rather than backwards,
  // since when a FrameState contains an elided StringConcat, we need to
  // reconstruct all of the FrameStates that have it as input, and since we
  // don't have uses, we have to visit it first and visit the users then.
  //
  // This is also true in the other direction: when a FrameState contains an
  // elided StringConcat, we need to reconstruct its parent FrameStates, but in
  // that direction, it's easy since we can just recursively iterate the
  // parent_frame_state input.
  //
  // There is still a case that's not handle, when a parent frame state doesn't
  // contain an elided StringConcat but has one child that contains one and
  // another that doesn't. Something like:
  //
  // v1: FrameState(...)
  // v2: FrameState(v1, ...)
  // v3: FrameState(v1, StringConcat, ...)
  //
  // In that case, when visiting `v1` and `v2`, we'll decide to not reconstruct,
  // but when visiting `v3`, we'll decide to reconstruct `v1`. So, we'll end up
  // reconstructing `v1` and not `v2`. This is correct, because when we
  // reconstruct a FrameState that doesn't contain StringConcat, old and new IDs
  // are the same (this is CHECKed in the reducer in Deduplicator::RecordOldId).

  for (V<FrameState> frame_state_idx :
       base::Reversed(maybe_to_reconstruct_frame_states_)) {
    const FrameStateOp& frame_state =
        graph_.Get(frame_state_idx).Cast<FrameStateOp>();

    if (frame_state.inlined &&
        ShouldReconstructFrameState(frame_state.parent_frame_state())) {
      // If the parent frame state contains an elided StringConcat, then the IDs
      // in the parent frame state will change, and so the IDs in the current
      // frame state should also be updated (because 1) IDs in the current frame
      // state could refer to objects elided in the parent frame state and 2)
      // IDs in child frame states should never conflict with IDs in parent
      // frame states).
      RecursiveMarkAsShouldReconstruct(frame_state_idx);
      continue;
    }

    for (V<Any> input : frame_state.inputs()) {
      if (graph_.Get(input).Is<StringConcatOp>() && !IsEscaping(input)) {
        RecursiveMarkAsShouldReconstruct(frame_state_idx);
        break;
      }
    }
  }
}

}  // namespace v8::internal::compiler::turboshaft
