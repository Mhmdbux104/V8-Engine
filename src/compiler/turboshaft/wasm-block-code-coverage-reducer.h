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
      : coverage_counts_(__ data()->wasm_coverage_counts()) {
    PrepareForCoverageInstrumentation(__ data()->wasm_coverage_code_ranges());
  }

  bool CanAutoInlineBlocksWithSinglePredecessor() const { return false; }

  void Bind(Block* new_block) {
    auto graph = __ input_graph();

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

      if (code_range_index != kNoCodeRange &&
          !is_block_instrumented_[code_range_index]) {
        is_block_instrumented_[code_range_index] = true;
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
    V<WordPtr> counter_array =
        __ WordPtrConstant(reinterpret_cast<uintptr_t>(coverage_counts_));
    V<Word32> value = __ LoadOffHeap(counter_array, offset_to_counter_value,
                                     MemoryRepresentation::Uint32());
    V<Word32> incremented_value = __ Word32Add(value, 1);
    __ StoreOffHeap(counter_array, incremented_value,
                    MemoryRepresentation::Uint32(), offset_to_counter_value);
  }

  size_t operations_emitted_in_current_block_ = 0;
  uint32_t* coverage_counts_;

  // Maps a coverage block to the index of the corresponding code-range index.
  // kNoCodeRange indicates that no instrumentation should be emitted from this
  // Turboshaft block.
  typedef int CoverageBlockStartPos;
  typedef int CoverageBlockIndex;
  static constexpr CoverageBlockIndex kNoCodeRange = -1;
  ZoneVector<CoverageBlockIndex> tsblock_code_range_map_{Asm().phase_zone()};

  // This vector records if coverage instrumentation has already been emitted
  // for each code-range in {__ data()->wasm_coverage_code_ranges()}.
  ZoneVector<bool> is_block_instrumented_{Asm().phase_zone()};

  // We emit coverage instrumentation code for the basic blocks pre-calculated
  // by the {BasicBlockCalculator} and passed in
  // {data()->wasm_coverage_code_ranges()}. This set of code-ranges/basic-blocks
  // is different from the ones in graph.blocks_vector() calculated by
  // Turboshaft.
  //
  // Here we use the {coverage_block_map} to map a TS-block into the
  // corresponding coverage-block, which is the code-range that has the greatest
  // source-position that is <= to the TS-block source position.
  void PrepareForCoverageInstrumentation(
      const base::Vector<const wasm::WasmCodeRange>& coverage_code_ranges) {
    is_block_instrumented_.resize(coverage_code_ranges.size());
    auto graph = __ input_graph();

    // Initializes a map that, for each code-range, maps its start offset into
    // the code-range index. This is then used to find the code range that has
    // the highest source location which is smaller of a given code offset.
    std::map<CoverageBlockStartPos, CoverageBlockIndex> coverage_block_map;
    for (CoverageBlockIndex coverage_block_index = 0;
         coverage_block_index <
         static_cast<CoverageBlockIndex>(coverage_code_ranges.size());
         coverage_block_index++) {
      CoverageBlockStartPos coverage_block_start_pos =
          coverage_code_ranges[coverage_block_index].start;
      coverage_block_map.insert(
          {coverage_block_start_pos, coverage_block_index});
    }

    auto blocks = graph.blocks_vector();
    tsblock_code_range_map_.resize(blocks.size());

    // There can be multiple TS-blocks that correspond to the bytecode offsets
    // of the same coverage-block, and we need to select the "last successor".
    // For this reason, we traverse backwards the blocks in the graph and for
    // each block we "invalidate" the predecessor block that has the same start
    // position, so that no coverage instrumentation will be emitted for that
    // block.
    for (int i = static_cast<int>(blocks.size() - 1); i >= 0; i--) {
      if (tsblock_code_range_map_[i] == kNoCodeRange) continue;

      Block* block = blocks[i];
      SourcePosition start_pos = graph.source_positions()[block->begin()];
      for (const Block* pred : block->PredecessorsIterable()) {
        int pred_index = pred->index().id();

        SourcePosition pred_start_pos = graph.source_positions()[pred->begin()];
        bool dont_instrument_predecessor =
            (start_pos.ScriptOffset() == pred_start_pos.ScriptOffset());

        // Special case for blocks that have a backedge to a "loop" block.
        if ((pred_start_pos.ScriptOffset() >= start_pos.ScriptOffset()) &&
            block->IsLoop()) {
          dont_instrument_predecessor = true;
        }

        if (dont_instrument_predecessor) {
          DCHECK_LT(pred_index, tsblock_code_range_map_.size());
          tsblock_code_range_map_[pred_index] = kNoCodeRange;
        }

        // Find in the map the code-range that has the greatest source-position
        // that is not greater than the TS-block source position.
        auto it = coverage_block_map.upper_bound(start_pos.ScriptOffset());
        --it;
        tsblock_code_range_map_[i] = it->second;
      }
    }
  }
};

#include "undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
