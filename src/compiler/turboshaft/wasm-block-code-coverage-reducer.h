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

  WasmBlockCodeCoverageReducer() : func_index_(__ data()->wasm_func_index()) {}

  bool CanAutoInlineBlocksWithSinglePredecessor() const { return false; }

  void Bind(Block* new_block) {
    auto graph = __ input_graph();

    Next::Bind(new_block);

    // Reset counter.
    operations_emitted_in_current_block_ = 0;
  }

  void Finalize() {
    auto graph = __ input_graph();
    auto blocks = graph.blocks_vector();
    DCHECK_NOT_NULL(__ data()->coverage_code_ranges());
    __ data() -> coverage_code_ranges()->reserve(
        __ input_graph().blocks_vector().size());
    for (auto it = blocks.begin(); it != blocks.end(); it++) {
      Block* block = *it;
      OpIndex first_op = block->begin();
      SourcePosition first_pos = graph.source_positions()[first_op];
      OpIndex last_op = graph.PreviousIndex(block->end());
      SourcePosition last_pos = graph.source_positions()[last_op];
      // Code ranges are [from, to), where:
      // {from} is the code offset of the first byte of the first instruction in
      // the basic block.
      // {to} is the offset of the first byte of the control-block instruction
      // that ends the basic block.
      __ data() -> coverage_code_ranges()->emplace_back(
          first_pos.ScriptOffset(), last_pos.ScriptOffset());
    }
  }

  template <Opcode opcode, typename Continuation, typename... Args>
  OpIndex ReduceOperation(Args... args) {
    // Those operations must be skipped here because we want to keep them at the
    // beginning of their blocks.
    static_assert(opcode != Opcode::kCatchBlockBegin);
    static_assert(opcode != Opcode::kDidntThrow);
    static_assert(opcode != Opcode::kParameter);

    if (0 == operations_emitted_in_current_block_++) {
      // If this is the first (non-skipped) operation in this block, emit
      // instrumentation.
      const int block_number = __ current_block() -> index().id();
      EmitBlockInstrumentation(block_number);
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

  void EmitBlockInstrumentation(int block_number) {
    V<Smi> func_index = __ SmiConstant(Smi::FromInt(func_index_));
    V<Smi> block_index = __ SmiConstant(Smi::FromInt(block_number));
    __ template WasmCallBuiltinThroughJumptable<
        BuiltinCallDescriptor::WasmTurbofanIncBlockCounter>(
        {func_index, block_index});
  }

  V<None> REDUCE_INPUT_GRAPH(Branch)(V<None> ig_index, const BranchOp& branch) {
    return Next::ReduceInputGraphBranch(ig_index, branch);
  }

 private:
  int func_index_;
  size_t operations_emitted_in_current_block_ = 0;
};

#include "undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_REDUCER_H_
