// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_

#include <limits>

#include "src/base/logging.h"
#include "src/base/vector.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/snapshot-table.h"
#include "src/compiler/turboshaft/typer.h"
#include "src/compiler/turboshaft/types.h"
#include "src/compiler/turboshaft/uniform-reducer-adapter.h"

#ifdef DEBUG
#define TRACE_TYPING(...)                                \
  do {                                                   \
    if (V8_UNLIKELY(v8_flags.turboshaft_trace_typing)) { \
      PrintF(__VA_ARGS__);                               \
    }                                                    \
  } while (false)

#define TRACE_TYPING_OK(str, ...) \
  TRACE_TYPING("\033[32m" str "\033[m", __VA_ARGS__)
#define TRACE_TYPING_FAIL(str, ...) \
  TRACE_TYPING("\033[31m" str "\033[m", __VA_ARGS__)
#else
#define TRACE_TYPING(...) ((void)0)
#define TRACE_TYPING_OK(str, ...) ((void)0)
#define TRACE_TYPING_FAIL(str, ...) ((void)0)
#endif  // DEBUG

namespace v8::internal::compiler::turboshaft {

template <typename Op>
V8_INLINE bool CanBeTyped(const Op& operation) {
  return operation.outputs_rep().size() > 0;
}

template <class Next>
class TypeInferenceReducer
    : public UniformReducerAdapter<TypeInferenceReducer, Next> {
  static_assert(next_is_bottom_of_assembler_stack<Next>::value);
  using table_t = SnapshotTable<Type>;

 public:
  using Adapter = UniformReducerAdapter<TypeInferenceReducer, Next>;
  using Next::Asm;
  using ArgT =
      base::append_tuple_type<typename Next::ArgT, TypeInferenceReducerArgs>;

  template <typename... Args>
  explicit TypeInferenceReducer(const std::tuple<Args...>& args)
      : Adapter(args),
        types_(Asm().output_graph().operation_types()),
        table_(Asm().phase_zone()),
        op_to_key_mapping_(Asm().phase_zone()),
        block_to_snapshot_mapping_(Asm().input_graph().block_count(),
                                   base::nullopt, Asm().phase_zone()),
        predecessors_(Asm().phase_zone()),
        isolate_(std::get<TypeInferenceReducerArgs>(args).isolate) {}

  template <typename Op, typename Continuation>
  OpIndex ReduceInputGraphOperation(OpIndex ig_index, const Op& operation) {
    OpIndex og_index = Continuation{this}.ReduceInputGraph(ig_index, operation);
    if (!og_index.valid()) return og_index;
#if 0
    if (CanBeTyped(operation)) {
      Type input_graph_type = Asm().GetType(ig_index);
      Type output_graph_type = GetType(og_index);
      DCHECK(!input_graph_type.IsInvalid());
      // If the type we have from the input graph if more precise, we keep it.
      if (output_graph_type.IsInvalid() ||
          input_graph_type.IsSubtypeOf(output_graph_type)) {
        SetTypeAtDefinition(og_index, input_graph_type);
      }
    }
#endif
    return og_index;
  }

  void Bind(Block* new_block, const Block* origin) {
    Next::Bind(new_block, origin);

    // Seal the current block first.
    if (table_.IsSealed()) {
      DCHECK_NULL(current_block_);
    } else {
      // If we bind a new block while the previous one is still unsealed, we
      // finalize it.
      DCHECK_NOT_NULL(current_block_);
      DCHECK(current_block_->index().valid());
      block_to_snapshot_mapping_[current_block_->index()] = table_.Seal();
      current_block_ = nullptr;
    }

    // Collect the snapshots of all predecessors.
    {
      predecessors_.clear();
      for (const Block* pred = new_block->LastPredecessor(); pred != nullptr;
           pred = pred->NeighboringPredecessor()) {
        base::Optional<table_t::Snapshot> pred_snapshot =
            block_to_snapshot_mapping_[pred->index()];
        DCHECK(pred_snapshot.has_value());
        predecessors_.push_back(pred_snapshot.value());
      }
      std::reverse(predecessors_.begin(), predecessors_.end());
    }

    // Start a new snapshot for this block by merging information from
    // predecessors.
    {
      auto MergeTypes = [&](table_t::Key,
                            base::Vector<Type> predecessors) -> Type {
        DCHECK_GT(predecessors.size(), 0);
        Type result_type = predecessors[0];
        for (size_t i = 1; i < predecessors.size(); ++i) {
          result_type = Type::LeastUpperBound(result_type, predecessors[i],
                                              Asm().graph_zone());
        }
        return result_type;
      };

      table_.StartNewSnapshot(base::VectorOf(predecessors_), MergeTypes);
    }

    // Check if the predecessor is a branch that allows us to refine a few
    // types.
    if (new_block->HasExactlyNPredecessors(1)) {
      Block* predecessor = new_block->LastPredecessor();
      const Operation& terminator =
          predecessor->LastOperation(Asm().output_graph());
      if (const BranchOp* branch = terminator.TryCast<BranchOp>()) {
        DCHECK(branch->if_true == new_block || branch->if_false == new_block);
        //        RefineTypesAfterBranch(branch, new_block, branch->if_true ==
        //        new_block);
      }
    }
    current_block_ = new_block;
  }

#if 0
  template <bool allow_implicit_word64_truncation>
  Type RefineWord32Type(const Type& type, const Type& refinement, Zone* zone) {
    // If refinement is Type::None(), the operation/branch is unreachable.
    if (refinement.IsNone()) return Type::None();
    DCHECK(refinement.IsWord32());
    if constexpr (allow_implicit_word64_truncation) {
      // Turboshaft allows implicit trunction of Word64 values to Word32. When
      // an operation on Word32 representation computes a refinement type, this
      // is going to be a Type::Word32() even if the actual {type} was Word64
      // before truncation. To correctly refine this type, we need to extend the
      // {refinement} to Word64 such that it reflects the corresponding values
      // in the original type (before truncation) before we intersect.
      if (type.IsWord64()) {
        return Word64Type::Intersect(
            type.AsWord64(),
            Typer::ExtendWord32ToWord64(refinement.AsWord32(), zone),
            Type::ResolutionMode::kOverApproximate, zone);
      }
    }
    // We limit the values of {type} to those in {refinement}.
    return Word32Type::Intersect(type.AsWord32(), refinement.AsWord32(),
                                 Type::ResolutionMode::kOverApproximate, zone);
  }

  void RefineTypesAfterBranch(const BranchOp* branch, Block* new_block,
                              bool then_branch) {
    Zone* zone = Asm().graph_zone();
    // Inspect branch condition.
    const Operation& condition = Asm().output_graph().Get(branch->condition());
    if (const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
      Type lhs = GetType(comparison->left());
      Type rhs = GetType(comparison->right());
      // If we don't have proper types, there is nothing we can do.
      if (lhs.IsInvalid() || rhs.IsInvalid()) return;

      // TODO(nicohartmann@): Might get rid of this once everything is properly
      // typed.
      if (lhs.IsAny() || rhs.IsAny()) return;
      DCHECK(!lhs.IsNone());
      DCHECK(!rhs.IsNone());

      const bool is_signed = ComparisonOp::IsSigned(comparison->kind);
      const bool is_less_than = ComparisonOp::IsLessThan(comparison->kind);
      Type l_refined;
      Type r_refined;

      switch (comparison->rep.value()) {
        case RegisterRepresentation::Word32(): {
          if (is_signed) {
            // TODO(nicohartmann@): Support signed comparison.
            return;
          }
          Word32Type l = Typer::TruncateWord32Input(lhs, true, zone).AsWord32();
          Word32Type r = Typer::TruncateWord32Input(rhs, true, zone).AsWord32();
          Type l_restrict, r_restrict;
          using OpTyper = WordOperationTyper<32>;
          if (is_less_than) {
            std::tie(l_restrict, r_restrict) =
                then_branch
                    ? OpTyper::RestrictionForUnsignedLessThan_True(l, r, zone)
                    : OpTyper ::RestrictionForUnsignedLessThan_False(l, r,
                                                                     zone);
          } else {
            std::tie(l_restrict, r_restrict) =
                then_branch
                    ? OpTyper::RestrictionForUnsignedLessThanOrEqual_True(l, r,
                                                                          zone)
                    : OpTyper::RestrictionForUnsignedLessThanOrEqual_False(
                          l, r, zone);
          }

          // Special handling for word32 restriction, because the inputs might
          // have been truncated from word64 implicitly.
          l_refined = RefineWord32Type<true>(lhs, l_restrict, zone);
          r_refined = RefineWord32Type<true>(rhs, r_restrict, zone);
          break;
        }
        case RegisterRepresentation::Float64(): {
          Float64Type l = lhs.AsFloat64();
          Float64Type r = rhs.AsFloat64();
          Type l_restrict, r_restrict;
          using OpTyper = FloatOperationTyper<64>;
          if (is_less_than) {
            std::tie(l_restrict, r_restrict) =
                then_branch ? OpTyper::RestrictionForLessThan_True(l, r, zone)
                            : OpTyper::RestrictionForLessThan_False(l, r, zone);
          } else {
            std::tie(l_restrict, r_restrict) =
                then_branch
                    ? OpTyper::RestrictionForLessThanOrEqual_True(l, r, zone)
                    : OpTyper::RestrictionForLessThanOrEqual_False(l, r, zone);
          }

          l_refined =
              l_restrict.IsNone()
                  ? Type::None()
                  : Float64Type::Intersect(l, l_restrict.AsFloat64(), zone);
          r_refined =
              l_restrict.IsNone()
                  ? Type::None()
                  : Float64Type::Intersect(r, r_restrict.AsFloat64(), zone);
          break;
        }
        default:
          return;
      }

      // TODO(nicohartmann@):
      DCHECK(l_refined.IsSubtypeOf(lhs));
      DCHECK(r_refined.IsSubtypeOf(rhs));
      const std::string branch_str = branch->ToString().substr(0, 40);
      USE(branch_str);
      TRACE_TYPING_OK("Br   %3d:%-40s\n",
                      Asm().output_graph().Index(*branch).id(),
                      branch_str.c_str());
      RefineOperationType(new_block, comparison->left(), l_refined,
                          then_branch ? 'T' : 'F');
      RefineOperationType(new_block, comparison->right(), r_refined,
                          then_branch ? 'T' : 'F');
    }
  }

  void RefineOperationType(Block* new_block, OpIndex op, const Type& type,
                           char case_for_tracing) {
    DCHECK(op.valid());
    DCHECK(!type.IsInvalid());

    TRACE_TYPING_OK(
        "  %c: %3d:%-40s ~~> %s\n", case_for_tracing, op.id(),
        Asm().output_graph().Get(op).ToString().substr(0, 40).c_str(),
        type.ToString().c_str());

    auto key_opt = op_to_key_mapping_[op];
    DCHECK(key_opt.has_value());
    table_.Set(*key_opt, type);

#ifdef DEBUG
    std::vector<std::pair<OpIndex, Type>>& refinement =
        Asm().output_graph().block_type_refinement()[new_block->index()];
    refinement.push_back(std::make_pair(op, type));
#endif

    // TODO(nicohartmann@): One could push the refined type deeper into the
    // operations.
  }

  OpIndex ReduceBranch(OpIndex condition, Block* if_true, Block* if_false,
                       BranchHint hint) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceBranch(condition, if_true, if_false, hint);
    }

    Type condition_type = GetType(condition);
    if (condition_type.IsInvalid()) goto no_change;
    DCHECK(condition_type.IsWord32());
    const auto t = condition_type.AsWord32();

    // TODO(nicohartmann@): Maybe should not do optimizations here, but leave
    // this to TypedOptimizationsReducer.
    if (!t.Contains(0)) {
      // Branch is always true. Generate goto instead.
      return Next::ReduceGoto(if_true);
    }
    if (auto constant = t.try_get_constant()) {
      if (*constant == 0) {
        // Branch is always false. Generate goto instead.
        return Next::ReduceGoto(if_false);
      }
    }
    goto no_change;
  }

  OpIndex ReducePendingLoopPhi(OpIndex first, RegisterRepresentation rep,
                               OpIndex old_backedge_index) {
    OpIndex index = Next::ReducePendingLoopPhi(first, rep, old_backedge_index);

    // For now we need to use the maximal type.
    // TODO(nicohartmann@): Optimize this when we run a fixpoint analysis.
    Type result_type = Typer::TypeForRepresentation(rep);
    SetType(index, result_type);
    return index;
  }

  OpIndex ReducePhi(base::Vector<const OpIndex> inputs,
                    RegisterRepresentation rep) {
    OpIndex index = Next::ReducePhi(inputs, rep);

    Type result_type = Type::None();
    for (const OpIndex input : inputs) {
      Type type = types_[input];
      if (type.IsInvalid()) {
        type = Typer::TypeForRepresentation(rep);
      }
      // TODO(nicohartmann@): Should all temporary types be in the
      // graph_zone()?
      result_type =
          Type::LeastUpperBound(result_type, type, Asm().graph_zone());
    }

    SetType(index, result_type);
    return index;
  }

  OpIndex ReduceConstant(ConstantOp::Kind kind, ConstantOp::Storage value) {
    OpIndex index = Next::ReduceConstant(kind, value);
    if (!index.valid()) return index;

    Type type = Typer::TypeConstant(kind, value);
    SetType(index, type);
    return index;
  }

  OpIndex ReduceProjection(OpIndex input, uint16_t idx,
                           RegisterRepresentation rep) {
    OpIndex index = Next::ReduceProjection(input, idx, rep);
    if (!index.valid()) return index;

    Type input_type = GetType(input);
    if (input_type.IsInvalid()) return index;

    Type type = Typer::TypeProjection(input_type, idx);
    SetType(index, type);
    return index;
  }

  OpIndex ReduceWordBinop(OpIndex left, OpIndex right, WordBinopOp::Kind kind,
                          WordRepresentation rep) {
    OpIndex index = Next::ReduceWordBinop(left, right, kind, rep);
    if (!index.valid()) return index;

    Type left_type = GetType(left);
    Type right_type = GetType(right);
    if (left_type.IsInvalid() || right_type.IsInvalid()) return index;

    Type result_type = Typer::TypeWordBinop(left_type, right_type, kind, rep,
                                            Asm().graph_zone());
    SetType(index, result_type);
    return index;
  }

  OpIndex ReduceOverflowCheckedBinop(OpIndex left, OpIndex right,
                                     OverflowCheckedBinopOp::Kind kind,
                                     WordRepresentation rep) {
    OpIndex index = Next::ReduceOverflowCheckedBinop(left, right, kind, rep);
    if (!index.valid()) return index;

    Type left_type = GetType(left);
    Type right_type = GetType(right);
    if (left_type.IsInvalid() || right_type.IsInvalid()) return index;
    Zone* zone = Asm().graph_zone();

    Type result_type =
        Typer::TypeOverflowCheckedBinop(left_type, right_type, kind, rep, zone);
    SetType(index, result_type);
    return index;
  }

  OpIndex ReduceFloatBinop(OpIndex left, OpIndex right, FloatBinopOp::Kind kind,
                           FloatRepresentation rep) {
    OpIndex index = Next::ReduceFloatBinop(left, right, kind, rep);
    if (!index.valid()) return index;

    Type left_type = GetType(left);
    Type right_type = GetType(right);
    Zone* zone = Asm().graph_zone();

    Type result_type = Type::Invalid();
    if (!left_type.IsInvalid() && !right_type.IsInvalid()) {
      result_type =
          Typer::TypeFloatBinop(left_type, right_type, kind, rep, zone);
    }

    SetType(index, result_type);
    return index;
  }

  OpIndex ReduceComparison(OpIndex left, OpIndex right, ComparisonOp::Kind kind,
                           RegisterRepresentation rep) {
    OpIndex index = Next::ReduceComparison(left, right, kind, rep);
    if (!index.valid()) return index;

    Type left_type = GetType(left);
    Type right_type = GetType(right);
    if (left_type.IsInvalid() || right_type.IsInvalid()) return index;

    Zone* zone = Asm().graph_zone();
    Type result_type = Type::Invalid();
    switch (rep.value()) {
      case RegisterRepresentation::Word32(): {
        result_type =
            Typer::TypeWord32Comparison(left_type, right_type, kind, zone);
        break;
      }
      default:
        // TODO(nicohartmann@): Support remaining {rep}s.
        break;
    }

    SetType(index, result_type);
    return index;
  }

  OpIndex ReduceCheckTurboshaftTypeOf(OpIndex input, RegisterRepresentation rep,
                                      Type type, bool successful) {
    Type input_type = GetType(input);
    if (input_type.IsSubtypeOf(type)) {
      OpIndex index = Next::ReduceCheckTurboshaftTypeOf(input, rep, type, true);
      TRACE_TYPING_OK(
          "CTOF %3d:%-40s\n  P: %3d:%-40s ~~> %s\n", index.id(),
          Asm().output_graph().Get(index).ToString().substr(0, 40).c_str(),
          input.id(),
          Asm().output_graph().Get(input).ToString().substr(0, 40).c_str(),
          input_type.ToString().c_str());
      return index;
    }
    if (successful) {
      FATAL(
          "Checking type %s of operation %d:%s failed after it passed in a "
          "previous phase",
          type.ToString().c_str(), input.id(),
          Asm().output_graph().Get(input).ToString().c_str());
    }
    OpIndex index =
        Next::ReduceCheckTurboshaftTypeOf(input, rep, type, successful);
    TRACE_TYPING_FAIL(
        "CTOF %3d:%-40s\n  F: %3d:%-40s ~~> %s\n", index.id(),
        Asm().output_graph().Get(index).ToString().substr(0, 40).c_str(),
        input.id(),
        Asm().output_graph().Get(input).ToString().substr(0, 40).c_str(),
        input_type.ToString().c_str());
    return index;
  }
#endif

 private:
  void SetTypeAtDefinition(OpIndex index, const Type& type) {
    DCHECK_IMPLIES(!types_[index].IsInvalid(),
                   types_[index].Equals(GetType(index)));
    SetType(index, type);
  }

  Type GetType(const OpIndex index) {
    if (auto key = op_to_key_mapping_[index]) return table_.Get(*key);
    return Type::Invalid();
  }

  void SetType(const OpIndex index, const Type& result_type) {
    DCHECK(!result_type.IsInvalid());
    if (auto key_opt = op_to_key_mapping_[index]) {
      table_.Set(*key_opt, result_type);
      // The new type we see might be unrelated to the existing type because
      // of value numbering. It may run the typer multiple times on the same
      // index if the last operation gets removed and the index reused.
      DCHECK(result_type.IsSubtypeOf(types_[index]));
      types_[index] = result_type;
      DCHECK(!types_[index].IsInvalid());
    } else {
      auto key = table_.NewKey(Type::None());
      table_.Set(key, result_type);
      types_[index] = result_type;
      op_to_key_mapping_[index] = key;
    }

    TRACE_TYPING(
        "\033[%smType %3d:%-40s ==> %s\033[0m\n",
        (result_type.IsInvalid() ? "31" : "32"), index.id(),
        Asm().output_graph().Get(index).ToString().substr(0, 40).c_str(),
        (result_type.IsInvalid() ? "" : result_type.ToString().c_str()));
  }

#if 0

#ifdef DEBUG
  void Verify(OpIndex input_index, OpIndex output_index) {
    DCHECK(input_index.valid());
    DCHECK(output_index.valid());

    const auto& input_type = Asm().input_graph().operation_types()[input_index];
    const auto& output_type = types_[output_index];

    if (input_type.IsInvalid()) return;
    DCHECK(!output_type.IsInvalid());

    const bool is_okay = output_type.IsSubtypeOf(input_type);

    TRACE_TYPING(
        "\033[%s %3d:%-40s %-40s\n     %3d:%-40s %-40s\033[0m\n",
        is_okay ? "32mOK  " : "31mFAIL", input_index.id(),
        Asm().input_graph().Get(input_index).ToString().substr(0, 40).c_str(),
        input_type.ToString().substr(0, 40).c_str(), output_index.id(),
        Asm().output_graph().Get(output_index).ToString().substr(0, 40).c_str(),
        output_type.ToString().substr(0, 40).c_str());

    if (V8_UNLIKELY(!is_okay)) {
      FATAL(
          "\033[%s %3d:%-40s %-40s\n     %3d:%-40s %-40s\033[0m\n",
          is_okay ? "32mOK  " : "31mFAIL", input_index.id(),
          Asm().input_graph().Get(input_index).ToString().substr(0, 40).c_str(),
          input_type.ToString().substr(0, 40).c_str(), output_index.id(),
          Asm()
              .output_graph()
              .Get(output_index)
              .ToString()
              .substr(0, 40)
              .c_str(),
          output_type.ToString().substr(0, 40).c_str());
    }
  }
#endif

#endif

  void RemoveLast(OpIndex index_of_last_operation) {
    if (auto key_opt = op_to_key_mapping_[index_of_last_operation]) {
      op_to_key_mapping_[index_of_last_operation] = base::nullopt;
      TRACE_TYPING_OK(
          "REM  %3d:%-40s %-40s\n", index_of_last_operation.id(),
          Asm()
              .output_graph()
              .Get(index_of_last_operation)
              .ToString()
              .substr(0, 40)
              .c_str(),
          types_[index_of_last_operation].ToString().substr(0, 40).c_str());
      types_[index_of_last_operation] = Type::Invalid();
    } else {
      DCHECK(types_[index_of_last_operation].IsInvalid());
    }
    Next::RemoveLast(index_of_last_operation);
  }

 private:
  GrowingSidetable<Type>& types_;
  table_t table_;
  const Block* current_block_ = nullptr;
  GrowingSidetable<base::Optional<table_t::Key>> op_to_key_mapping_;
  GrowingBlockSidetable<base::Optional<table_t::Snapshot>>
      block_to_snapshot_mapping_;
  // {predecessors_} is used during merging, but we use an instance variable for
  // it, in order to save memory and not reallocate it for each merge.
  ZoneVector<table_t::Snapshot> predecessors_;
  Isolate* isolate_;
};

}  // namespace v8::internal::compiler::turboshaft

#ifdef DEBUG
#undef TRACE_TYPING
#undef TRACE_TYPING_OK
#undef TRACE_TYPING_FAIL
#endif  // DEBUG

#endif  // V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_
