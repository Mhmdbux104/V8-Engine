// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_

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
      : func_index_(__ data()->wasm_func_index()),
        coverage_code_ranges_(__ data()->wasm_coverage_code_ranges()),
        coverage_counts_(__ data()->wasm_coverage_counts()) {}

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
      // We emit coverage instrumentation code for the basic blocks
      // pre-calculated by the {BasicBlockCalculator} and passed in
      // {data()->wasm_coverage_code_ranges()}. This set of basic blocks is
      // different from the ones in graph.blocks_vector() calculated by
      // Turboshaft.
      // Here we use {next_coverage_block_index_} to iterate over the coverage
      // blocks. We emit instrumentation code only if the bytecode offset of the
      // first operation in the current TS-block is located after the start
      // offset of the current coverage-block.
      if (next_coverage_block_index_ <
          static_cast<int>(coverage_code_ranges_->size())) {
        auto graph = __ input_graph();
        Block* block = graph.blocks_vector()[__ current_block()->index().id()];
        OpIndex first_op = block->begin();
        int first_pos = graph.source_positions()[first_op].ScriptOffset();
        if (first_pos >=
            (*coverage_code_ranges_)[next_coverage_block_index_].start) {
          EmitBlockInstrumentation(next_coverage_block_index_++);
        }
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

  int func_index_;
  size_t operations_emitted_in_current_block_ = 0;
  int next_coverage_block_index_ = 0;
  std::vector<wasm::WasmCodeRange>* coverage_code_ranges_;
  uint32_t* coverage_counts_;
};

#include "undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
