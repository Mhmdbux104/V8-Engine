// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_ANALYZER_H_
#define V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_ANALYZER_H_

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

class TypeInferenceAnalysis {
 public:
  explicit TypeInferenceAnalysis(Graph& graph, Zone* phase_zone)
      : graph_(graph),
        types_(graph.op_id_count(), Type{}, phase_zone),
        table_(phase_zone),
        op_to_key_mapping_(phase_zone),
        block_to_snapshot_mapping_(graph.block_count(), base::nullopt,
                                   phase_zone),
        predecessors_(phase_zone),
        graph_zone_(graph.graph_zone()),
        cache_(graph.graph_zone()) {}

  void Run() {
    TRACE_TYPING("=== Running Type Inference Analysis ===\n");
    for (uint32_t unprocessed_count = 0;
         unprocessed_count < graph_.block_count();) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_count);
      ++unprocessed_count;

      const Block& block = graph_.Get(block_index);
      ProcessBlock<false>(block, &unprocessed_count);
    }
    TRACE_TYPING("=== Completed Type Inference Analysis ===\n");

    std::swap(graph_.operation_types(), types_);
  }

  template <bool revisit_loop_header>
  void ProcessBlock(const Block& block, uint32_t* unprocessed_count) {
    DCHECK_IMPLIES(revisit_loop_header, block.IsLoop());

    // Seal the current block first.
    if (table_.IsSealed()) {
      DCHECK_NULL(current_block_);
    } else {
      // If we process a new block while the previous one is still unsealed, we
      // finalize it.
      DCHECK_NOT_NULL(current_block_);
      DCHECK(current_block_->index().valid());
      block_to_snapshot_mapping_[current_block_->index()] = table_.Seal();
      current_block_ = nullptr;
    }

    // Collect the snapshots of all predecessors.
    {
      predecessors_.clear();
      for (const Block* pred = block.LastPredecessor(); pred != nullptr;
           pred = pred->NeighboringPredecessor()) {
        base::Optional<table_t::Snapshot> pred_snapshot =
            block_to_snapshot_mapping_[pred->index()];
        if (pred_snapshot.has_value()) {
          predecessors_.push_back(pred_snapshot.value());
        } else {
          // The only case where we might not have a snapshot for the
          // predecessor is when we visit a loop header for the first time.
          DCHECK(block.IsLoop() && pred == block.LastPredecessor());
        }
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
          result_type =
              Type::LeastUpperBound(result_type, predecessors[i], graph_zone_);
        }
        return result_type;
      };

      table_.StartNewSnapshot(base::VectorOf(predecessors_), MergeTypes);
    }

    // Check if the predecessor is a branch that allows us to refine a few
    // types.
    if constexpr (revisit_loop_header) {
      DCHECK(block.HasExactlyNPredecessors(2));
    } else if (block.HasExactlyNPredecessors(1)) {
      Block* predecessor = block.LastPredecessor();
      const Operation& terminator = predecessor->LastOperation(graph_);
      if (const BranchOp* branch = terminator.TryCast<BranchOp>()) {
        DCHECK(branch->if_true == &block || branch->if_false == &block);
        RefineTypesAfterBranch(branch, &block, branch->if_true == &block);
      }
    }
    current_block_ = &block;

    bool loop_needs_revisit = false;
    auto op_range = graph_.OperationIndices(block);
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);

      switch (op.opcode) {
        case Opcode::kBranch:
        case Opcode::kDeoptimize:
        case Opcode::kDeoptimizeIf:
        case Opcode::kFrameState:
        case Opcode::kReturn:
        case Opcode::kStore:
          // These operations do not produce any output that needs to be typed.
          DCHECK_EQ(0, op.outputs_rep().size());
          break;
        case Opcode::kCheckTurboshaftTypeOf:
          ProcessCheckTurboshaftTypeOf(index,
                                       op.Cast<CheckTurboshaftTypeOfOp>());
          break;
        case Opcode::kComparison:
          ProcessComparison(index, op.Cast<ComparisonOp>());
          break;
        case Opcode::kConstant:
          ProcessConstant(index, op.Cast<ConstantOp>());
          break;
        case Opcode::kFloatBinop:
          ProcessFloatBinop(index, op.Cast<FloatBinopOp>());
          break;
        case Opcode::kOverflowCheckedBinop:
          ProcessOverflowCheckedBinop(index, op.Cast<OverflowCheckedBinopOp>());
          break;
        case Opcode::kProjection:
          ProcessProjection(index, op.Cast<ProjectionOp>());
          break;
        case Opcode::kWordBinop:
          ProcessWordBinop(index, op.Cast<WordBinopOp>());
          break;
        case Opcode::kPendingLoopPhi:
          // Input graph must not contain PendingLoopPhi.
          UNREACHABLE();
        case Opcode::kPhi:
          if constexpr (revisit_loop_header) {
            loop_needs_revisit =
                ProcessLoopPhi(index, op.Cast<PhiOp>()) || loop_needs_revisit;
          } else {
            ProcessPhi(index, op.Cast<PhiOp>());
          }
          break;
        case Opcode::kGoto: {
          const GotoOp& gto = op.Cast<GotoOp>();
          // Check if this is a backedge.
          if (gto.destination->IsLoop() &&
              gto.destination->index() < current_block_->index()) {
            ProcessBlock<true>(*gto.destination, unprocessed_count);
          }
          break;
        }
        default:
          // TODO(nicohartmann@): Support remaining operations. For now we
          // compute fallback types.
          if (op.outputs_rep().empty()) {
            TRACE_TYPING_FAIL("NO OUTPUT REPS: %s", op.ToString().c_str());
            break;
          }
          DCHECK_LT(0, op.outputs_rep().size());
          SetType(index,
                  Typer::TypeForRepresentation(op.outputs_rep(), graph_zone_),
                  false, true);
          break;
      }
    }

    if constexpr (revisit_loop_header) {
      if (loop_needs_revisit) {
        // This is a loop header and the loop body needs to be revisited. Reset
        // {unprocessed_count} to the loop header's successor.
        *unprocessed_count =
            std::min(*unprocessed_count, block.index().id() + 1);
      }
    }
  }

  void ProcessCheckTurboshaftTypeOf(OpIndex index,
                                    const CheckTurboshaftTypeOfOp& check) {
    Type input_type = GetType(check.input());

    if (input_type.IsSubtypeOf(check.type)) {
      TRACE_TYPING_OK(
          "CTOF %3d:%-40s\n  P: %3d:%-40s ~~> %s\n", index.id(),
          graph_.Get(index).ToString().substr(0, 40).c_str(),
          check.input().id(),
          graph_.Get(check.input()).ToString().substr(0, 40).c_str(),
          input_type.ToString().c_str());
    } else if (check.successful) {
      FATAL(
          "Checking type %s of operation %d:%s failed after it passed in a "
          "previous phase",
          check.type.ToString().c_str(), check.input().id(),
          graph_.Get(check.input()).ToString().c_str());
    } else {
      TRACE_TYPING_FAIL(
          "CTOF %3d:%-40s\n  F: %3d:%-40s ~~> %s\n", index.id(),
          graph_.Get(index).ToString().substr(0, 40).c_str(),
          check.input().id(),
          graph_.Get(check.input()).ToString().substr(0, 40).c_str(),
          input_type.ToString().c_str());
    }
  }

  void ProcessComparison(OpIndex index, const ComparisonOp& comparison) {
    Type left_type = GetType(comparison.left());
    Type right_type = GetType(comparison.right());

    Type result_type = Typer::TypeComparison(
        left_type, right_type, comparison.rep, comparison.kind, graph_zone_);
    SetType(index, result_type);
  }

  void ProcessConstant(OpIndex index, const ConstantOp& constant) {
    Type type = Typer::TypeConstant(constant.kind, constant.storage);
    SetType(index, type);
  }

  void ProcessFloatBinop(OpIndex index, const FloatBinopOp& binop) {
    Type left_type = GetType(binop.left());
    Type right_type = GetType(binop.right());

    Type result_type = Typer::TypeFloatBinop(left_type, right_type, binop.kind,
                                             binop.rep, graph_zone_);
    SetType(index, result_type);
  }

  bool ProcessLoopPhi(OpIndex index, const PhiOp& phi) {
    Type old_type = GetTypeAtDefinition(index);
    Type new_type = ComputeTypeForPhi(phi);

    if (old_type.IsInvalid()) {
      SetType(index, new_type);
      return true;
    }

    // If the new type is smaller, we narrow it without revisiting the loop.
    if (new_type.IsSubtypeOf(old_type)) {
      TRACE_TYPING_OK("LOOP %3d:%-40s (FIXPOINT)\n  N:     %-40s ~~> %-40s\n",
                      index.id(),
                      graph_.Get(index).ToString().substr(0, 40).c_str(),
                      old_type.ToString().c_str(), new_type.ToString().c_str());

      SetType(index, new_type, true);
      return false;
    }

    // Otherwise, the new type is larger and we widen and revisit the loop.
    TRACE_TYPING_OK("LOOP %3d:%-40s (REVISIT)\n  W:     %-40s ~~> %-40s\n",
                    index.id(),
                    graph_.Get(index).ToString().substr(0, 40).c_str(),
                    old_type.ToString().c_str(), new_type.ToString().c_str());

    new_type = Widen(old_type, new_type);
    SetType(index, new_type);
    return true;
  }

  void ProcessOverflowCheckedBinop(OpIndex index,
                                   const OverflowCheckedBinopOp& binop) {
    Type left_type = GetType(binop.left());
    Type right_type = GetType(binop.right());

    Type result_type = Typer::TypeOverflowCheckedBinop(
        left_type, right_type, binop.kind, binop.rep, graph_zone_);
    SetType(index, result_type);
  }

  void ProcessPhi(OpIndex index, const PhiOp& phi) {
    Type result_type = ComputeTypeForPhi(phi);
    SetType(index, result_type);
  }

  void ProcessProjection(OpIndex index, const ProjectionOp& projection) {
    Type input_type = GetType(projection.input());

    Type result_type;
    if (input_type.IsNone()) {
      result_type = Type::None();
    } else if (input_type.IsTuple()) {
      const TupleType& tuple = input_type.AsTuple();
      DCHECK_LT(projection.index, tuple.size());
      result_type = tuple.element(projection.index);
      DCHECK(result_type.IsSubtypeOf(
          Typer::TypeForRepresentation(projection.rep)));
    } else {
      result_type = Typer::TypeForRepresentation(projection.rep);
    }

    SetType(index, result_type);
  }

  void ProcessWordBinop(OpIndex index, const WordBinopOp& binop) {
    Type left_type = GetType(binop.left());
    Type right_type = GetType(binop.right());

    Type result_type = Typer::TypeWordBinop(left_type, right_type, binop.kind,
                                            binop.rep, graph_zone_);
    SetType(index, result_type);
  }

  Type ComputeTypeForPhi(const PhiOp& phi) {
    Type result_type = GetTypeOrDefault(phi.inputs()[0], Type::None());
    for (size_t i = 1; i < phi.inputs().size(); ++i) {
      Type input_type = GetTypeOrDefault(phi.inputs()[i], Type::None());
      result_type = Type::LeastUpperBound(result_type, input_type, graph_zone_);
    }
    return result_type;
  }

  void RefineTypesAfterBranch(const BranchOp* branch, const Block* new_block,
                              bool then_branch) {
    Zone* zone = graph_zone_;
    // Inspect branch condition.
    const Operation& condition = graph_.Get(branch->condition());
    if (const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
      Type lhs = GetType(comparison->left());
      Type rhs = GetType(comparison->right());

      const bool is_signed = ComparisonOp::IsSigned(comparison->kind);
      const bool is_less_than = ComparisonOp::IsLessThan(comparison->kind);
      Type l_refined;
      Type r_refined;

      if (lhs.IsNone() || rhs.IsNone()) {
        l_refined = r_refined = Type::None();
      } else if (lhs.IsAny() || rhs.IsAny()) {
        // If either side has any type, there is not much we can do.
        return;
      } else {
        switch (comparison->rep.value()) {
          case RegisterRepresentation::Word32(): {
            if (is_signed) {
              // TODO(nicohartmann@): Support signed comparison.
              return;
            }
            Word32Type l =
                Typer::TruncateWord32Input(lhs, true, zone).AsWord32();
            Word32Type r =
                Typer::TruncateWord32Input(rhs, true, zone).AsWord32();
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
                      ? OpTyper::RestrictionForUnsignedLessThanOrEqual_True(
                            l, r, zone)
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
                  then_branch
                      ? OpTyper::RestrictionForLessThan_True(l, r, zone)
                      : OpTyper::RestrictionForLessThan_False(l, r, zone);
            } else {
              std::tie(l_restrict, r_restrict) =
                  then_branch
                      ? OpTyper::RestrictionForLessThanOrEqual_True(l, r, zone)
                      : OpTyper::RestrictionForLessThanOrEqual_False(l, r,
                                                                     zone);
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
      }

      const std::string branch_str = branch->ToString().substr(0, 40);
      USE(branch_str);
      TRACE_TYPING_OK("Br   %3d:%-40s\n", graph_.Index(*branch).id(),
                      branch_str.c_str());
      // In some cases, the refined type is not a subtyp eof the old type,
      // because it cannot be represented precisely. In this case we keep the
      // old type to be stable.
      if (l_refined.IsSubtypeOf(lhs)) {
        RefineOperationType(new_block, comparison->left(), l_refined,
                            then_branch ? 'T' : 'F');
      }
      if (r_refined.IsSubtypeOf(rhs)) {
        RefineOperationType(new_block, comparison->right(), r_refined,
                            then_branch ? 'T' : 'F');
      }
    }
  }

  void RefineOperationType(const Block* new_block, OpIndex op, const Type& type,
                           char case_for_tracing) {
    DCHECK(op.valid());
    DCHECK(!type.IsInvalid());

    TRACE_TYPING_OK("  %c: %3d:%-40s ~~> %s\n", case_for_tracing, op.id(),
                    graph_.Get(op).ToString().substr(0, 40).c_str(),
                    type.ToString().c_str());

    auto key_opt = op_to_key_mapping_[op];
    DCHECK(key_opt.has_value());
    table_.Set(*key_opt, type);

#ifdef DEBUG
    std::vector<std::pair<OpIndex, Type>>& refinement =
        graph_.block_type_refinement()[new_block->index()];
    refinement.push_back(std::make_pair(op, type));
#endif

    // TODO(nicohartmann@): One could push the refined type deeper into the
    // operations.
  }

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

  void SetType(OpIndex index, Type result_type, bool allow_narrowing = false,
               bool is_fallback_for_unsupported_operation = false) {
    DCHECK(!result_type.IsInvalid());
    //    DCHECK_IMPLIES(!allow_narrowing && !types_[index].IsInvalid(),
    //                   types_[index].IsSubtypeOf(result_type));

    if (auto key_opt = op_to_key_mapping_[index]) {
      table_.Set(*key_opt, result_type);
      types_[index] = result_type;
    } else {
      auto key = table_.NewKey(Type::None());
      op_to_key_mapping_[index] = key;
      table_.Set(key, result_type);
      types_[index] = result_type;
    }

    if (!is_fallback_for_unsupported_operation) {
      TRACE_TYPING_OK("Type %3d:%-40s ==> %s\n", index.id(),
                      graph_.Get(index).ToString().substr(0, 40).c_str(),
                      result_type.ToString().c_str());
    } else {
      // TODO(nicohartmann@): Remove the fallback case once all operations are
      // supported.
      TRACE_TYPING_FAIL("TODO %3d:%-40s ==> %s\n", index.id(),
                        graph_.Get(index).ToString().substr(0, 40).c_str(),
                        result_type.ToString().c_str());
    }
  }

  Type GetTypeOrInvalid(const OpIndex index) {
    if (auto key = op_to_key_mapping_[index]) return table_.Get(*key);
    return Type::Invalid();
  }

  Type GetTypeOrDefault(OpIndex index, const Type& default_type) {
    Type t = GetTypeOrInvalid(index);
    if (t.IsInvalid()) return default_type;
    return t;
  }

  Type GetType(OpIndex index) {
    Type t = GetTypeOrInvalid(index);
    if (t.IsInvalid()) {
      // TODO(nicohartmann@): This is a fallback mechanism as long as not all
      // operations are properly typed. Remove this once typing is complete.
      const Operation& op = graph_.Get(index);
      return Typer::TypeForRepresentation(op.outputs_rep(), graph_zone_);
    }
    return t;
  }

  Type GetTypeAtDefinition(OpIndex index) const { return types_[index]; }

  Type Widen(const Type& old_type, const Type& new_type) {
    if (new_type.IsAny()) return new_type;
    // We might have to relax this eventually and widen different types.
    DCHECK_EQ(old_type.kind(), new_type.kind());

    switch (old_type.kind()) {
      case Type::Kind::kWord32:
        // TODO(nicohartmann@): Reevaluate whether exponential widening is
        // better here.
        //
        // return WordOperationTyper<32>::WidenExponential(old_type.AsWord32(),
        // new_type.AsWord32(), graph_zone_);
        return WordOperationTyper<32>::WidenMaximal(
            old_type.AsWord32(), new_type.AsWord32(), graph_zone_);
      case Type::Kind::kWord64:
        // TODO(nicohartmann@): Reevaluate whether exponential widening is
        // better here.
        //
        // return WordOperationTyper<64>::WidenExponential(old_type.AsWord64(),
        // new_type.AsWord64(), graph_zone_);
        return WordOperationTyper<64>::WidenMaximal(
            old_type.AsWord64(), new_type.AsWord64(), graph_zone_);
      case Type::Kind::kFloat32:
        // TODO(nicohartmann@): Implement proper widening.
        return Float32Type::Any();
      case Type::Kind::kFloat64:
        // TODO(nicohartmann@): Implement proper widening.
        return Float64Type::Any();
      default:
        // TODO(nicohartmann@): Handle remaining cases.
        UNREACHABLE();
    }
  }

 private:
  Graph& graph_;
  GrowingSidetable<Type> types_;
  using table_t = SnapshotTable<Type>;
  table_t table_;
  const Block* current_block_ = nullptr;
  GrowingSidetable<base::Optional<table_t::Key>> op_to_key_mapping_;
  GrowingBlockSidetable<base::Optional<table_t::Snapshot>>
      block_to_snapshot_mapping_;
  // {predecessors_} is used during merging, but we use an instance variable for
  // it, in order to save memory and not reallocate it for each merge.
  ZoneVector<table_t::Snapshot> predecessors_;
  Zone* graph_zone_;

  // Cache a few common types.
  struct Cache {
    explicit Cache(Zone* zone) : zone_(zone) {}

    Zone* zone_;
    const Word32Type bool_type = Word32Type::Set({0, 1}, zone_);
  } cache_;
};

}  // namespace v8::internal::compiler::turboshaft

#ifdef DEBUG
#undef TRACE_TYPING
#undef TRACE_TYPING_OK
#undef TRACE_TYPING_FAIL
#endif  // DEBUG

#endif  // V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_ANALYZER_H_
