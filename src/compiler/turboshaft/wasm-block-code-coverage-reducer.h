// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/builtin-call-descriptors.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/uniform-reducer-adapter.h"

namespace v8::internal::compiler::turboshaft {

#include "define-assembler-macros.inc"

template <typename Next>
class WasmBlockCodeCoverageReducer
    : public UniformReducerAdapter<WasmBlockCodeCoverageReducer, Next> {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(WasmBlockCodeCoverage)
  using Adapter = UniformReducerAdapter<WasmBlockCodeCoverageReducer, Next>;

  WasmBlockCodeCoverageReducer()
      : coverage_counters_address_(
            __ data()->wasm_coverage_counters_address()) {
    PrepareForCoverageInstrumentation(__ data()->wasm_coverage_code_ranges());
  }

  bool CanAutoInlineBlocksWithSinglePredecessor() const { return false; }

  void Bind(Block* new_block) {
    Next::Bind(new_block);

    // Reset counter.
    operations_emitted_in_current_block_ = 0;
  }

  template <Opcode opcode, typename Continuation, typename... Args>
  OpIndex ReduceOperation(Args... args) {
    // Those operations must be skipped here because we want to keep them at the
    // beginning of their blocks.
    static_assert(opcode != Opcode::kCatchBlockBegin);
    static_assert(opcode != Opcode::kDidntThrow);
    static_assert(opcode != Opcode::kParameter);

    // If this is the first (non-skipped) operation in this block, emit
    // instrumentation.
    if (0 == operations_emitted_in_current_block_++) {
      DCHECK(__ current_block()->IsBound());

      // Blocks for the current graph can have a different block-id than the
      // origin block from the input graph.
      const Block* origin = __ current_block() -> OriginForBlockEnd();

      int tsblock_index = origin->index().id();
      CoverageBlockIndex code_range_index =
          tsblock_code_range_map_[tsblock_index];

      if (code_range_index != kNoCodeRange) {
        EmitBlockInstrumentation(code_range_index);
      }
    }
    return Continuation{this}.Reduce(args...);
  }

  V<Object> REDUCE(Parameter)(int32_t parameter_index,
                              RegisterRepresentation rep,
                              const char* debug_name) {
    // Skip generic callback as we don't want to emit instrumentation BEFORE
    // this operation.
    return Next::ReduceParameter(parameter_index, rep, debug_name);
  }

  V<Any> REDUCE(CatchBlockBegin)() {
    // Skip generic callback as we don't want to emit instrumentation BEFORE
    // this operation.
    return Next::ReduceCatchBlockBegin();
  }

  V<Any> REDUCE(DidntThrow)(
      V<Any> throwing_operation, bool has_catch_block,
      const base::Vector<const RegisterRepresentation>* results_rep,
      OpEffects throwing_op_effects) {
    // Skip generic callback as we don't want to emit instrumentation BEFORE
    // this operation.
    return Next::ReduceDidntThrow(throwing_operation, has_catch_block,
                                  results_rep, throwing_op_effects);
  }

  V<None> REDUCE_INPUT_GRAPH(Branch)(V<None> ig_index, const BranchOp& branch) {
    return Next::ReduceInputGraphBranch(ig_index, branch);
  }

 private:
  void EmitBlockInstrumentation(int block_number) {
    int offset_to_counter_value = block_number * kInt32Size;
    V<WordPtr> counter_array = __ WordPtrConstant(
        reinterpret_cast<uintptr_t>(coverage_counters_address_));
    V<Word32> value = __ LoadOffHeap(counter_array, offset_to_counter_value,
                                     MemoryRepresentation::Uint32());
    V<Word32> incremented_value = __ Word32Add(value, 1);
    __ StoreOffHeap(counter_array, incremented_value,
                    MemoryRepresentation::Uint32(), offset_to_counter_value);
  }

  // We emit coverage instrumentation code for the basic blocks pre-calculated
  // by the {BasicBlockCalculator} and passed in
  // data()->wasm_coverage_code_ranges()}. This set of code-ranges represents
  // the set of basic blocks found in the module (by BasicBlockCalculator).
  // These are different from the blocks in graph.blocks_vector() calculated by
  // Turboshaft (here named "TS-blocks"), and that have their own code ranges
  // stored in {graph.source_positions()}.
  //
  // We cannot use the code ranges calculated by Turboshaft for code coverage
  // because they contain holes, and the code ranges of different blocks often
  // overlap. Instead we try to map the TS-blocks to the code ranges calculated
  // by the {BasicBlockCalculator}. This provides the additional benefit that we
  // use the same code ranges both for Liftoff and for Turbofan code coverage.
  //
  // This function initializes a {tsblock_code_range_map_} map that associates
  // each TS-block to the corresponding "Liftoff" code-range.
  // For example, with this simple Wasm function:
  //
  // code                           BasicBlockCalculator
  // offset                         code-range
  // -----------------------------------------
  //  0   fn([i32])->[i32]          0 [0, 4]
  //  1      local.get(0)
  //  3      if
  // -----------------------------------------
  //  5          i32.const(0)       1 [5, 7]
  //  7          return
  // -----------------------------------------
  //  8      end                    2 [8, 8]
  // -----------------------------------------
  //  9      i32.const(1)           3 [9, 11]
  // 11   end
  // -----------------------------------------
  //
  // Turboshaft generates this graph, with seven basic blocks. In this diagram
  // the the blocks are named as in a Turbolizer graph, with 'M#' that
  // represents a merge block and 'B#' that represents a normal block. The
  // numbers in square brackets are the [start, end] source position for each
  // block, available in {graph.source_positions()}.
  //
  //          +----+
  //          | M0 | [0, 0]
  //          +----+
  //   +--------+--------+
  //   v                 v
  // +----+            +----+
  // | B1 | [0, 0]     | B2 | [0, 0]
  // +----+            +----+
  //                     v
  //                   +----+
  //                   | M3 | [0, 3]
  //                   +----+
  //            +--------+--------+
  //            v(T)              v(F)
  //          +----+            +----+
  //          | B4 | [5, 7]     | B5 | [7, 7]
  //          +----+            +----+
  //                              v
  //                            +----+
  //                            | M6 | [9, 11]
  //                            +----+
  //
  // As result, we want to produce the following mapping:
  //
  //  TS-block   ->  basic block
  //  M0 [0, 0]      kNoCodeRange
  //  B1 [0, 0]      kNoCodeRange
  //  B2 [0, 0]      kNoCodeRange
  //  M3 [0, 3]      0 [0, 4]
  //  B4 [5, 7]      1 [5, 7]
  //  B5 [7, 7]      1 [5, 7]
  //  M6 [5, 7]      3 [9, 11]
  //
  // Here basic block 2 is unreachable. We only emit coverage instrumentation
  // for the TS-blocks for which tsblock_code_range_map_[block_index] is not
  // {kNoCodeRange}.
  //
  void PrepareForCoverageInstrumentation(
      base::Vector<const wasm::WasmCodeRange> coverage_code_ranges) {
    auto graph = __ input_graph();

    auto blocks = graph.blocks_vector();
    tsblock_code_range_map_.resize(blocks.size());

    const base::Vector<const wasm::WasmCodeRange>& code_ranges =
        __ data() -> wasm_coverage_code_ranges();
    DCHECK_GT(code_ranges.size(), 0);

    // 1. Fill {tsblock_code_range_map_}, which associate each TS-block with the
    // corresponding code-range, which is the code-range that has the smallest
    // end offset that is smaller or equal to the TS-block end code offset.
    {
      size_t block_index = 0;
      Block* block = blocks[block_index];
      OpIndex last_op = graph.PreviousIndex(block->end());
      int end_pos = graph.source_positions()[last_op].ScriptOffset();

      for (size_t code_range_index = 0;
           code_range_index < code_ranges.size() && block_index < blocks.size();
           code_range_index++) {
        int curr_range_end = code_ranges[code_range_index].end;
        while (end_pos <= curr_range_end) {
          tsblock_code_range_map_[block_index] =
              static_cast<int>(code_range_index);
          if (++block_index == blocks.size()) break;
          block = blocks[block_index];
          last_op = graph.PreviousIndex(block->end());
          end_pos = graph.source_positions()[last_op].ScriptOffset();
        }
      }
    }

    // 2. There can be multiple TS-blocks mapped to the same code-range, and we
    // want to count the code range only once in every possible execution path.
    // For this reason. we discard (do not instrument) all the ancestors of a
    // TS-block that map to the same code-range.
    for (int i = static_cast<int>(blocks.size() - 1); i >= 0; i--) {
      InvalidatePredecessorsWithSameCodeRange(blocks[i]);
    }

    // 3. The Turboshaft graph generator can create multiple blocks that
    // correspond to a Turboshaft code-range of a single instruction (like
    // 'end', 'br_table', 'throw') and all these blocks get mapped to the same
    // "Liftoff" code-range.
    //
    // For example, in the diagram above blocks B4 and B5 both corresponds to
    // the code-range #1, which is only executed in the 'True' arm of the M3 if
    // branch. Therefore B5 should not be instrumented for coverage. The code
    // below implements an heuristics to try to find these cases.

    for (int i = static_cast<int>(blocks.size() - 1); i >= 0; i--) {
      const Block* block = blocks[i];
      SourcePosition start_pos = graph.source_positions()[block->begin()];
      OpIndex last_op = graph.PreviousIndex(block->end());
      SourcePosition end_pos = graph.source_positions()[last_op];

      // If the current block is not mapped to a single byte offset, ignore it.
      if (end_pos.ScriptOffset() > start_pos.ScriptOffset()) {
        continue;
      }

      bool do_not_instrument = false;
      for (int prev_index = i - 1; prev_index >= 0 && !do_not_instrument;
           prev_index--) {
        // Enumerates all blocks that precedes the current block and that are
        // mapped to the same code range.
        if (tsblock_code_range_map_[prev_index] != tsblock_code_range_map_[i]) {
          continue;
        }

        const Block* prev = blocks[prev_index];
        SourcePosition prev_start_pos = graph.source_positions()[prev->begin()];
        OpIndex prev_last_op = graph.PreviousIndex(prev->end());
        SourcePosition prev_end_pos = graph.source_positions()[prev_last_op];

        // If the previous block also maps to a single byte offset, ignore it.
        if (prev_start_pos.ScriptOffset() == prev_end_pos.ScriptOffset()) {
          continue;
        } else if (prev_end_pos.ScriptOffset() != start_pos.ScriptOffset()) {
          break;
        }

        // There is another block that maps to the same code range and whose
        // TS-end-offset matches the TS-start-offset of the current block.
        // Therefore we should not emit instrumentation for the current block.
        do_not_instrument = true;
        break;
      }

      if (do_not_instrument) {
        tsblock_code_range_map_[i] = kNoCodeRange;
      }
    }
  }

  typedef int CoverageBlockStartPos;
  typedef int CoverageBlockIndex;

  void InvalidatePredecessorsWithSameCodeRange(const Block* block) {
    ZoneVector<bool> visited{Asm().phase_zone()};
    visited.resize(tsblock_code_range_map_.size());
    InvalidatePredecessorsWithSameCodeRange(block, visited);
  }

  void InvalidatePredecessorsWithSameCodeRange(const Block* block,
                                               ZoneVector<bool>& visited) {
    int block_index = block->index().id();
    visited[block_index] = true;
    if (tsblock_code_range_map_[block_index] == kNoCodeRange) return;

    for (const Block* pred : block->PredecessorsIterable()) {
      int pred_index = pred->index().id();
      bool dont_instrument_predecessor = tsblock_code_range_map_[block_index] ==
                                         tsblock_code_range_map_[pred_index];
      if (dont_instrument_predecessor) {
        DCHECK_LT(pred_index, tsblock_code_range_map_.size());
        if (!visited[pred_index]) {
          InvalidatePredecessorsWithSameCodeRange(pred, visited);
        }
        tsblock_code_range_map_[pred_index] = kNoCodeRange;
      }
    }
  }

  size_t operations_emitted_in_current_block_ = 0;
  Address coverage_counters_address_;

  // Maps a coverage block to the index of the corresponding code-range index.
  // kNoCodeRange indicates that no instrumentation should be emitted from this
  // Turboshaft block.
  static constexpr CoverageBlockIndex kNoCodeRange = -1;
  ZoneVector<CoverageBlockIndex> tsblock_code_range_map_{Asm().phase_zone()};
};

#include "undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
