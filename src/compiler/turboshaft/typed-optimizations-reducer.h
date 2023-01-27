// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPED_OPTIMIZATIONS_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_TYPED_OPTIMIZATIONS_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/type-inference-analyzer.h"
#include "src/compiler/turboshaft/uniform-reducer-adapter.h"

namespace v8::internal::compiler::turboshaft {

template <typename Next>
class TypedOptimizationsReducer
    : public UniformReducerAdapter<TypedOptimizationsReducer, Next> {
 public:
  using Adapter = UniformReducerAdapter<TypedOptimizationsReducer, Next>;
  using Next::Asm;

  template <typename... Args>
  explicit TypedOptimizationsReducer(const std::tuple<Args...>& args)
      : Adapter(args),
        analyzer_(Asm().modifiable_input_graph(), Asm().phase_zone()) {}

  ~TypedOptimizationsReducer() {
    // Copy type refinements to input graph after they have been swapped
    // to be able to --trace-turbo them.
#ifdef DEBUG
    Asm().modifiable_input_graph().block_type_refinement() =
        Asm().output_graph().block_type_refinement();
#endif  // DEBUG
  }

  void Analyze() {
    analyzer_.Run();
    Next::Analyze();
  }

  OpIndex ReduceInputGraphBranch(OpIndex ig_index, const BranchOp& operation) {
    Type condition_type = GetType(operation.condition());
    if (!condition_type.IsInvalid()) {
      if (condition_type.IsNone()) {
        Asm().Unreachable();
        return OpIndex::Invalid();
      }
      condition_type =
          Typer::TruncateWord32Input(condition_type, true, Asm().graph_zone());
      DCHECK(condition_type.IsWord32());
      if (auto c = condition_type.AsWord32().try_get_constant()) {
        Asm().Goto(*c == 0 ? Asm().MapToNewGraph(operation.if_false->index())
                           : Asm().MapToNewGraph(operation.if_true->index()));
        return OpIndex::Invalid();
      }
    }
    return Adapter::ReduceInputGraphBranch(ig_index, operation);
  }

  template <typename Op, typename Continuation>
  OpIndex ReduceInputGraphOperation(OpIndex ig_index, const Op& operation) {
    Type type = GetType(ig_index);
    OpIndex index = OpIndex::Invalid();
    if (type.IsNone()) {
      // This operation is dead. Remove it.
      //      return GetDeadValue(operation.outputs_rep()[0]);
      return OpIndex::Invalid();
    } else if (type.IsInvalid()) {
      // No change.
    } else {
      switch (type.kind()) {
        case Type::Kind::kWord32: {
          auto w32 = type.AsWord32();
          if (auto c = w32.try_get_constant()) {
            index = Asm().Word32Constant(*c);
          }
          break;
        }
        case Type::Kind::kWord64: {
          auto w64 = type.AsWord64();
          if (auto c = w64.try_get_constant()) {
            index = Asm().Word64Constant(*c);
          }
          break;
        }
        case Type::Kind::kFloat32: {
          auto f32 = type.AsFloat32();
          if (f32.is_only_nan()) {
            index = Asm().Float32Constant(nan_v<32>);
          } else if (f32.is_only_minus_zero()) {
            index = Asm().Float32Constant(-0.0f);
          } else if (auto c = f32.try_get_constant()) {
            index = Asm().Float32Constant(*c);
          }
          break;
        }
        case Type::Kind::kFloat64: {
          auto f64 = type.AsFloat64();
          if (f64.is_only_nan()) {
            index = Asm().Float64Constant(nan_v<64>);
          } else if (f64.is_only_minus_zero()) {
            index = Asm().Float64Constant(-0.0);
          } else if (auto c = f64.try_get_constant()) {
            index = Asm().Float64Constant(*c);
          }
          break;
        }
        default:
          break;
      }
    }

    if (!index.valid()) {
      index = Continuation{this}.ReduceInputGraph(ig_index, operation);
      if (!index.valid()) return index;
    }
    //    if (!type.IsInvalid()) {
    //      Asm().output_graph().operation_types()[index] = type;
    //    }
    return index;
  }

  template <Opcode opcode, typename Continuation, typename... Args>
  OpIndex ReduceOperation(Args... args) {
    return Continuation{this}.Reduce(args...);
  }

  Type GetType(const OpIndex index) {
    return Asm().input_graph().operation_types()[index];
  }

  OpIndex GetDeadValue(RegisterRepresentation rep) {
    DCHECK_LT(static_cast<size_t>(rep.value()),
              sizeof(dead_values_) / sizeof(OpIndex));
    auto& dv = dead_values_[static_cast<uint8_t>(rep.value())];
    if (!dv.valid()) dv = Asm().DeadValue(rep);
    return dv;
  }

 private:
  TypeInferenceAnalysis analyzer_;
  OpIndex dead_values_[6];
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_TYPED_OPTIMIZATIONS_REDUCER_H_
