// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/string-builder-optimization-reducer.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/opmasks.h"
#include "src/objects/string.h"

namespace v8::internal::compiler::turboshaft {

#ifdef DEBUG
#define TRACE(x)                                  \
  do {                                            \
    /* TODO: use flag instead of "true". */\
    if ((true)) StdoutStream() << x << std::endl; \
  } while (false)
#else
#define TRACE(x)
#endif

// This constant is just used to document that we only allow constants on the
// right hand side of string builders, and to make it easier to get rid of this
// limitation later (ie, we'll just have to go over all uses of
// kOnlyAllowConstantsOnRhs and update them, rather than looking through the
// whole code and hoping to not miss important bits).
static constexpr bool kOnlyAllowConstantsOnRhs = true;


namespace {
bool OpcodeDoesNotEscapeStringConcat(const Operation& op) {
  // If the following static_assert fails, then ObjectIs probably gained a
  // slow-path that could make its input escape, and we should allow ObjectIs
  // here only with specific kinds.
  static_assert(!ObjectIsOp::effects.can_write() &&
                !ObjectIsOp::effects.can_allocate);
  switch (op.opcode) {
    case Opcode::kStringLength:
    case Opcode::kStringAt:
    case Opcode::kStringIndexOf:
    case Opcode::kStringToCaseIntl:
    case Opcode::kStringComparison:
    case Opcode::kObjectIs:
    case Opcode::kFrameState:
      return true;

    // TODO(dmercadier): also allow StringToNumber.
    
    case Opcode::kStringConcat:
    case Opcode::kNewConsString:
      // TODO: really?
      return true;
    
    default:
      return false;
  }
}

}  // namespace

// Returns true if {node} is considered as a literal string by the string
// builder optimizer:
//    - it's a literal string
//    - or it's a kStringFromSingleCharCode
bool  StringBuilderOptimizationAnalyzer::IsLiteralString(V<String> idx) {
  const Operation& op = graph_.Get(idx);
  if (const ConstantOp* cst = op.TryCast<Opmask::kHeapConstant>()) {
    HeapObjectRef heap_obj = MakeRefAssumeMemoryFence(broker_, cst->handle());
    return heap_obj.IsString() && heap_obj.AsString().IsContentAccessible();
  }

  if (const ConvertUntaggedToJSPrimitiveOp* convert =
          op.TryCast<ConvertUntaggedToJSPrimitiveOp>()) {
    // Check if this is a CharCode->String conversion.
    return convert->input_interpretation ==
               ConvertUntaggedToJSPrimitiveOp::InputInterpretation::kCharCode &&
           convert->kind ==
               ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kString;
  }

  return false;
}


void StringBuilderOptimizationAnalyzer::MarkExit(const Operation& op) {
    // TODO: implement
}

void StringBuilderOptimizationAnalyzer::ProcessStringConcat(
    OpIndex idx, StringConcatView string_concat) {
  TRACE("Considering concat at " << idx);
  V<String> left = string_concat.left;
  V<String> right = string_concat.right;

  if (std::optional<Status> right_status = TryGetStatus(right)) {
    // This is a concatenation where the right part is part of another string
    // builder. If {left} is in another string builder, then this would require
    // copying {right} to make it immutable (because, as part of a string
    // builder, it's currently mutable). And even if {left} isn't in another
    // string builder, this would require appending to the left of a string
    // builder, which we currently don't support. Also, we currently only
    // support constants on the right side of string builders.
    TRACE("> Right is string builder ==> invalidating left and right.");
    static_assert(kOnlyAllowConstantsOnRhs);
    Invalidate(right_status->id);

    // TODO: we could allow {right} to be a finished string builder.

    // If {left} was a string builder, we need to invalidate it as well because
    // the concatenation will assume that {left} is constant, which isn't the
    // case.
    InvalidateIfStringBuilder(left);
    return;
  }

  if (std::optional<Status> left_status = TryGetStatus(left)) {
    TRACE("> Left is string builder.");

    if (left_status->state == State::kEndStringBuilder) {
      // {left} is a finished string builder --> leaving this concat as is.
      // TODO: we could consider starting a new string builder here.
      TRACE(">> left is already finished.");
      return;
    }

    if (!availability_.Get(left)) {
      // {left} is already not available anymore and isn't the end of the string
      // builder. This means that the current pattern isn't compatible with our
      // string builder scheme.
      TRACE(">> left is not available ==> invalidating.");
      Invalidate(left_status->id);
      // TODO: we could start a new string builder here.
      return;
    }

    if (!IsLiteralString(right)) {
      // TODO: mark as end instead?
      TRACE(">> Right isn't constant ==> invalidating.");
      static_assert(kOnlyAllowConstantsOnRhs);
      Invalidate(left_status->id);
      return;
    }

    TRACE(">> Appending to string builder!");
    AppendToStringBuilderAfter(idx, left);
    return;
  }

  if (IsLiteralString(right)) {
    // We could start a string builder here.
    TRACE("> Marking as StringBuilder start. id=" << next_string_builder_id_);
    StartStringBuilder(idx);
    return;
  }

  // This is just a regular concatenation that won't impact any string builders.
  DCHECK(!TryGetStatus(left));
  DCHECK(!TryGetStatus(right));
  return;  
}


void StringBuilderOptimizationAnalyzer::ProcessPhi(OpIndex idx, const PhiOp& op) {
  if (current_block_->IsLoop()) {
    DCHECK_EQ(op.input_count, 2);
    OpIndex first = op.input(0);
    if (std::optional<Status> first_status = TryGetStatus(first)) {
      TRACE("Appending loop phi " << idx);
      AppendLoopPhiToStringBuilderAfter(idx, first);
      return;
    }
  }

  // If all predecessors are available and are part of the same string builder,
  // we can merge them.
  if (std::optional<Status> first_input_status = TryGetStatus(op.input(0));
      first_input_status.has_value() &&
      availability_.GetPredecessorValue(op.input(0), 0)) {
    bool can_merge = true;
    for (int i = 1; i < op.input_count; i++) {
      if (std::optional<Status> this_input_status = TryGetStatus(op.input(i));
          !this_input_status.has_value() ||
          !availability_.GetPredecessorValue(op.input(i), i) ||
          first_input_status->id != this_input_status->id) {
        can_merge = false;
      }
    }

    if (can_merge) {
      AppendToStringBuilderAfter(idx, op.inputs(), first_input_status->id);
      return;
    }
  }

  // If we reach here, then we couldn't merge predecessor ==> we invalidate all of them.

  // For now, we disable Phis in string builders. This could be relaxed more or
  // less easily.
  // TODO: allow phis in string builders.
  // TODO: consider unique inputs rather than all inputs.
  for (int i = 0; i < op.input_count; i++) {
    OpIndex input = op.input(i);   
    // TODO: consider whether Invalidate or MarkAsEnd is the right thing to do.
    //InvalidateIfStringBuilder(input);
    if (TryGetStatus(input)) {
      if (availability_.GetPredecessorValue(input, i)) {
        TRACE("On Phi " << idx << " => marking as end input " << input);
        MarkAsEnd(input);
      } else {
        TRACE("On Phi " << idx << " => invalidating unavailable input " << input);
        InvalidateIfStringBuilder(input);
      }
    }
  }
}

void StringBuilderOptimizationAnalyzer::ProcessGoto(OpIndex, const GotoOp& gto) {
  if (!gto.is_backedge) return;

  const Block* loop_header = gto.destination;

  // We might want to update {availability_} for successors of the loop. We'll
  // thus reopen the loop header snapshot to compute availability.
  FinishBlock(*current_block_);
  BeginBlock(*loop_header);

  TRACE("On backedge going to header " << loop_header->index());
  for (OpIndex phi_idx = loop_header->begin(); phi_idx != loop_header->end();
       phi_idx = graph_.NextIndex(phi_idx)) {
    if (const PhiOp* phi = graph_.Get(phi_idx).TryCast<PhiOp>()) {
      if (std::optional<Status> phi_status = TryGetStatus(phi_idx)) {
        TRACE("> Loop phi is in string builder : " << phi_idx);
        DCHECK_EQ(phi_status->state, State::kPendingPhi);
        OpIndex backedge_input_idx = phi->input(1);
        if (std::optional<Status> backedge_status =
                TryGetStatus(backedge_input_idx)) {
          if (backedge_status->id == phi_status->id &&
              backedge_status->state == State::kInStringBuilder) {
            TRACE(">> backedge ("
                  << backedge_input_idx
                  << ") is also in string builder, confirming loop phi");
            GetStatus(phi_idx).state = State::kInStringBuilder;
            string_builders_[phi_status->id].has_loop_phi = true;
            // Since we're exiting the loop, we can mark the loop phi as
            // available again.
            availability_.Set(phi_idx, true);
            continue;
          }
        }
        // Otherwise, the string builder didn't "continue" in the loop -> we
        // invalidate it all together. Note that this is a bit aggressive: we
        // could just end it before this loop.
        // TODO: be less aggressive.
        TRACE(">> backedge is not in string builder, invalidating.");
        Invalidate(phi_status->id);
      }
    }
  }

  // And we close the snapshot again.
  FinishBlock(*loop_header);
}

void StringBuilderOptimizationAnalyzer::ProcessOther(OpIndex idx, const Operation& op) {
  for (OpIndex input : op.inputs()) {
    std::optional<Status> status = TryGetStatus(input);
    if (!status.has_value()) continue;
    if (status->state == State::kEndStringBuilder) {
      // This string builder is finished, so it's now a regular string.
      continue;
    }

    TRACE("Other operation " << idx << " uses string builder input " << input);

    if (!availability_.Get(input)) {
      // {input} is not available anymore (ie, there is a following StringConcat
      // that has mutated {input} in place), so we have to invalidate its string
      // builder.
      // TODO(dmercadier): instead of invalidating the whole string builder, we
      // could just mark {input} as End of its string builder and invalidate
      // following nodes.
      Invalidate(status->id);
      TRACE("> input not available ==> invalidating.");
      continue;
    }

    if (!OpcodeDoesNotEscapeStringConcat(op)) {
      switch (status->state) {

        case State::kInStringBuilder:
          // {op} makes {input} escape, but we don't want string builders to
          // escape before they are finished. We thus mark {op} as the end of
          // its string builder.
          DCHECK(availability_.Get(input));
          TRACE("> marking as end.");
          MarkAsEnd(input);
          break;

        case State::kBeginStringBuilder:
        case State::kPendingPhi:
          // The string builders ends too early, so we invalidate it.
          // TODO(dmercadier): for PendingPhi, we could just end the string
          // builder on the previous node (ie, the 1st input).
          TRACE("> Begin or PendingPhi ==> invalidating.");
          Invalidate(status->id);
          break;

        case State::kConfirmedInStringBuilder:
        case State::kEndStringBuilder:
        case State::kEndStringBuilderLoopPhi:
        case State::kUnvisited:
        case State::kInvalid:
        case State::kNumberOfState:
          UNREACHABLE();
      }
    }
  }
}

void StringBuilderOptimizationAnalyzer::BeginBlock(const Block& block) {
  current_block_ = &block;
  DCHECK(availability_.IsSealed());

  base::SmallVector<AvailabilityTable::Snapshot, 8> predecessors;
  for (const Block* pred : block.PredecessorsIterable()) {
    AvailabilityTable::MaybeSnapshot pred_snapshot =
        block_availability_snapshots_[pred->index()];
    if (pred_snapshot.has_value()) {
      predecessors.push_back(pred_snapshot.value());
    } else {
      // TODO: also check that we are on the backedge.
      DCHECK(block.IsLoop());
      // TODO: actually... maybe we need to invalidate stuff here. Is it even
      // possible that a string builder is made unavailable within a loop
      // without going through a loop phi? I guess it is... Something like:
      //
      //   let str = <string builder>
      //   for (...) {
      //     bar(str);
      //   }
      //
      // Also, we need to make it so that this doesn't lead to finalizing the
      // string builder multiple times (alternatively, just forbid this
      // pattern). Seems that we'll need a LoopFinder to figure out loop info
      // btw.

      // TODO: also... maybe we need to revisit loops then, no? Or just
      // invalidate if revisitation seems necessary?
    }
  }
  std::reverse(predecessors.begin(), predecessors.end());

  auto merge = [&](AvailabilityTable::Key key,
                   base::Vector<const bool> predecessors) {
    // {key} should only be marked as available if it's available in all
    // predecessors.
    return std::all_of(predecessors.begin(), predecessors.end(),
                       [](bool b) { return b; });
  };

  availability_.StartNewSnapshot(base::VectorOf(predecessors), merge);
}

void StringBuilderOptimizationAnalyzer::FinishBlock(const Block& block) {
  if (!availability_.IsSealed()) {
    block_availability_snapshots_[block.index()] =
        AvailabilityTable::MaybeSnapshot{availability_.Seal()};
  } else {
    DCHECK(block.LastOperation(graph_).Cast<GotoOp>().is_backedge);
  }
#ifdef DEBUG
  current_block_ = nullptr;
#endif
}

void StringBuilderOptimizationAnalyzer::Run() {
  USE(phase_zone_);
  USE(graph_);

  TRACE("\nStringBuilderOptimizationAnalyzer: Starting analysis.");

  // TODO: use AnalyzerIterator?

  for (const Block& block : graph_.blocks()) {
    BeginBlock(block);
    
    for (OpIndex idx = block.begin(); idx != block.end();
         idx = graph_.NextIndex(idx)) {
      const Operation& op = graph_.Get(idx);
      switch (op.opcode) {
        case Opcode::kStringConcat:
          ProcessStringConcat(idx, op.Cast<StringConcatOp>());
          break;
        case Opcode::kNewConsString:
          ProcessStringConcat(idx, op.Cast<NewConsStringOp>());
          break;
        case Opcode::kPhi:
          ProcessPhi(idx, op.Cast<PhiOp>());
          break;
        case Opcode::kGoto:
          ProcessGoto(idx, op.Cast<GotoOp>());
          break;
        default:
          ProcessOther(idx, op);
          break;
      }
    }

    FinishBlock(block);
  }

  // Invalidating all string builders that don't have loop phis.
  TRACE("Finalizing string builders.");
  for (auto& string_builder : string_builders_) {
    if (!string_builder.second.valid) {
      TRACE("> string builder id=" << string_builder.first << " has already been invalidated.");
    } else if (!string_builder.second.has_loop_phi) {
      TRACE("> Invalidating string builder id="
            << string_builder.first << " because it has no loop phis.");
      string_builder.second.valid = false;
    } else {
      TRACE("> string builder id=" << string_builder.first << " is confirmed.");
    }
  }
}

}  // namespace v8::internal::compiler::turboshaft