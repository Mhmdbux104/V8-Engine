// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_

#include <compare>

#include "src/compiler/turboshaft/analysis-base.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

enum class ConstraintInterpretation : uint8_t {
  kInt32,
  kUint32,
  kInt64,
  kUint64,
};

enum class ConstraintOperator : uint8_t {
  kEQ,
  kLT,
  kLE,
};

// Constraints have the form x + a op y + b, where x, y are (optional)
// variables, a, b are constants and op is one of {=, <, <=}.
struct Constraint {
  OptionalOpIndex x;
  OptionalOpIndex y;
  uint64_t a;
  uint64_t b;

  ConstraintOperator op;
  ConstraintInterpretation intp;

  Constraint(ConstraintInterpretation intp, OptionalOpIndex x, uint64_t a,
             ConstraintOperator op, OptionalOpIndex y, uint64_t b)
      : x(x), y(y), a(a), b(b), op(op), intp(intp) {}

  void Print(std::ostream& stream) const {
    auto PrintOp = [&]() {
      switch (op) {
        case ConstraintOperator::kEQ:
          stream << " = ";
          break;
        case ConstraintOperator::kLT:
          stream << " < ";
          break;
        case ConstraintOperator::kLE:
          stream << " ≤ ";
          break;
      }
    };
    switch (intp) {
      case ConstraintInterpretation::kInt32:
        PrintSideImpl<int32_t>(stream, x, a);
        PrintOp();
        PrintSideImpl<int32_t>(stream, y, b);
        break;
      case ConstraintInterpretation::kUint32:
        PrintSideImpl<uint32_t>(stream, x, a);
        PrintOp();
        PrintSideImpl<uint32_t>(stream, y, b);
        break;
      case ConstraintInterpretation::kInt64:
        PrintSideImpl<int64_t>(stream, x, a);
        PrintOp();
        PrintSideImpl<int64_t>(stream, y, b);
        break;
      case ConstraintInterpretation::kUint64:
        PrintSideImpl<uint64_t>(stream, x, a);
        PrintOp();
        PrintSideImpl<uint64_t>(stream, y, b);
        break;
    }
  }

 private:
  template <typename T>
  static void PrintSideImpl(std::ostream& stream, OptionalOpIndex v,
                            uint64_t k) {
    if (v.has_value()) stream << "v" << v.value().id();
    using bit64_t = std::conditional_t<std::is_signed_v<T>, int64_t, uint64_t>;
    const T c = static_cast<T>(base::bit_cast<bit64_t>(k));
    if (c == 0) {
      if (!v.has_value()) stream << c;
    } else if (c > 0) {
      stream << " + " << c;
    } else {
      stream << " - " << c;
    }
  }
};

class ConstraintSystem {
 public:
  explicit ConstraintSystem(Zone* zone) : constraints_(zone), zone_(zone) {}

  ConstraintSystem(const ConstraintSystem& other)
      : constraints_(other.constraints_), zone_(other.zone_) {}
  ConstraintSystem& operator=(const ConstraintSystem& other) {
    constraints_ = other.constraints_;
    zone_ = other.zone_;
    return *this;
  }

  void Add(ConstraintInterpretation intp, OptionalOpIndex x, uint64_t a,
           ConstraintOperator op, OptionalOpIndex y, uint64_t b) {
    constraints_.emplace_back(intp, x, a, op, y, b);
  }

  ConstraintSystem* Clone() const {
    return zone_->New<ConstraintSystem>(*this);
  }

  static ConstraintSystem* Create(Zone* zone) {
    return zone->New<ConstraintSystem>(zone);
  }

  static ConstraintSystem* Merge(
      base::Vector<const ConstraintSystem*> constraints) {
    DCHECK(!constraints.empty());
    // TODO:
    return Create(constraints[0]->zone());
  }

  void Print(std::ostream& stream, const std::string& line_sep = "\n") const {
    if (constraints_.size() > 0) {
      constraints_[0].Print(stream);
      for (size_t i = 1; i < constraints_.size(); ++i) {
        stream << line_sep;
        constraints_[i].Print(stream);
      }
    }
  }

  Zone* zone() const { return zone_; }

 private:
  ZoneVector<Constraint> constraints_;
  Zone* zone_;
};

class ConstraintAnalysis {
 public:
  ConstraintAnalysis(
      const Graph& graph,
      FixedOpIndexSidetable<const ConstraintSystem*>& constraints, Zone* zone)
      : graph_(graph),
        constraints_(constraints),
        block_exit_constraints_(graph.block_count(), zone),
        matcher_(graph_),
        zone_(zone) {}

  void Run() {
    for (uint32_t unprocessed_index = 0;
         unprocessed_index < graph_.block_count(); ++unprocessed_index) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_index);
      const Block& block = graph_.Get(block_index);

      ProcessBlock(block_index, block);
    }
  }

  void ProcessBlock(BlockIndex block_index, const Block& block,
                    bool revisit_loop_header = false) {
    DCHECK_NULL(current_constraints_);
    if (block.PredecessorCount() == 0) {
      // This is the entry block. We construct an empty constraint system.
      current_constraints_ = zone_->New<ConstraintSystem>(zone_);
    } else if (block.PredecessorCount() == 1) {
      // We only have one predecessor, so we just clone that's systems.
      const Block* pred = block.LastPredecessor();
      const ConstraintSystem* pred_constraints =
          block_exit_constraints_[pred->index()];
      current_constraints_ = pred_constraints->Clone();

      // If the predecessor is a branch, we might be able to refine constraints.
      if (const BranchOp* branch =
              pred->LastOperation(graph_).template TryCast<BranchOp>()) {
        const bool is_true = branch->if_true == &block;
        ProcessBranch(*branch, is_true);
      }
    } else {
      base::SmallVector<const ConstraintSystem*, 8> preds_constraints;
      for (const Block* pred : block.PredecessorsIterable()) {
        const ConstraintSystem* pred_constraints =
            block_exit_constraints_[pred->index()];
        if (pred_constraints == nullptr) {
          // The only way we miss a predecessor is from the loop backedge.
          DCHECK(block.IsLoop());
          DCHECK_EQ(pred, block.LastPredecessor());
        } else {
          preds_constraints.push_back(pred_constraints);
        }
      }
      current_constraints_ =
          ConstraintSystem::Merge(base::VectorOf(preds_constraints));
    }

    // Process operations in this block.
    auto op_range = graph_.OperationIndices(block);
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      constraints_[index] = current_constraints_;
      const Operation& op = graph_.Get(index);
      ProcessOperation(index, op);
    }

    // Store block snapshot.
    // TODO: Combine with previous snapshot?
    block_exit_constraints_[block_index] = current_constraints_;
    current_constraints_ = nullptr;
  }

  void ProcessOperation(OpIndex index, const Operation& operation) {
    switch (operation.opcode) {
      case Opcode::kWordBinop: {
        const WordBinopOp& binop = operation.Cast<WordBinopOp>();
        uint64_t rhs_constant;
        if (matcher_.MatchIntegralWordConstant(binop.right(), binop.rep,
                                               &rhs_constant)) {
          const auto intp = binop.rep == RegisterRepresentation::Word32()
                                ? ConstraintInterpretation::kUint32
                                : ConstraintInterpretation::kUint64;
          if (binop.kind == WordBinopOp::Kind::kAdd) {
            uint64_t unused;
            DCHECK(!matcher_.MatchIntegralWordConstant(binop.left(), binop.rep,
                                                       &unused));
            cs().Add(intp, index, 0, ConstraintOperator::kEQ, binop.left(),
                     rhs_constant);
            return;
          }
        }
        break;
      }
      default:
        break;
    }
  }

  void ProcessBranch(const BranchOp& branch, bool is_true) {
    const Operation& condition = graph_.Get(branch.condition());
    if (const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
      if (comparison->kind == ComparisonOp::Kind::kUnsignedLessThan &&
          comparison->rep == RegisterRepresentation::Word32()) {
        if (is_true) {
          cs().Add(ConstraintInterpretation::kUint32, comparison->left(), 0,
                   ConstraintOperator::kLT, comparison->right(), 0);
        }
      }
    }
  }

  ConstraintSystem& cs() {
    DCHECK_NOT_NULL(current_constraints_);
    return *current_constraints_;
  }

 private:
  const Graph& graph_;
  ConstraintSystem* current_constraints_ = nullptr;
  // NOTE: constraints_[idx] describes the constraints before operation idx.
  FixedOpIndexSidetable<const ConstraintSystem*>& constraints_;
  FixedBlockSidetable<const ConstraintSystem*> block_exit_constraints_;
  OperationMatcher matcher_;
  Zone* zone_;
};

template <typename Next>
class CheckMinimizationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  void Analyze() {
    FixedOpIndexSidetable<const ConstraintSystem*> constraints(
        graph_.op_id_count(), temp_zone_, &graph_);
    ConstraintAnalysis analysis(graph_, constraints, temp_zone_);

    analysis.Run();

    for (const Block& block : graph_.blocks()) {
      std::cout << "B" << block.index() << ":\n";
      auto op_range = graph_.OperationIndices(block);
      for (auto it = op_range.begin(); it != op_range.end(); ++it) {
        OpIndex index = *it;
        const Operation& op = graph_.Get(index);
        std::cout << "  [" << index << "]: " << op << "\n    ";
        const ConstraintSystem* cs = constraints[index];
        if (cs) {
          cs->Print(std::cout, "\n    ");
        }
        std::cout << "\n";
      }

      std::cout << "\n";
    }

    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(ConvertJSPrimitiveToUntaggedOrDeopt)(
      OpIndex ig_index, const ConvertJSPrimitiveToUntaggedOrDeoptOp& op) {
#if 0
    const std::pair<OpIndex, ValueInformation>* pinfo;
    if (value_info_.contains(ig_index, &pinfo)) {
      if (pinfo->first == op.input()) {
        const ValueInformation& info = pinfo->second;
        // Check if we can simplify this with the given information.
        using JSP = ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind;
        switch (op.from_kind) {
          case JSP::kNumberOrString: {
            if (info.object_kind == ValueInformation::kSmiObject) {
              // We can only have a Smi here, so we can simplify.
              return __ ConvertJSPrimitiveToUntagged(
                  __ MapToNewGraph(V<Smi>::Cast(op.input())),
                  ConvertJSPrimitiveToUntaggedOp::UntaggedKind::kArrayIndex,
                  ConvertJSPrimitiveToUntaggedOp::InputAssumptions::kSmi);
            }
            break;
          }
          default:
            break;
        }
      }
    }
#endif
    return Next::ReduceInputGraphConvertJSPrimitiveToUntaggedOrDeopt(ig_index,
                                                                     op);
  }

 private:
  const Graph& graph_{__ input_graph()};
  Zone* temp_zone_{__ phase_zone()};
  // SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>> value_info_{
  //     temp_zone_, &graph_};
};

#if 0
class ValueInformationAnalysis
    : public AnalysisBase<ValueInformation, ValueInformationAnalysis> {
  using Base = AnalysisBase<ValueInformation, ValueInformationAnalysis>;

 public:
  ValueInformationAnalysis(const Graph& graph, Zone* zone)
      : Base(graph, zone) {}

  void Run(
      SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>>& result) {
    result_ = &result;
    Base::RunSinglePassAnalysis();
  }

  void ProcessOperation(OpIndex index, const Operation& op) {
    switch (op.opcode) {
      case Opcode::kDeoptimizeIf:
        return ProcessDeoptimizeIf(index, op.Cast<DeoptimizeIfOp>());
      case Opcode::kConvertJSPrimitiveToUntaggedOrDeopt:
        return ProcessConvertJSPrimitiveToUntaggedOrDeopt(
            index, op.Cast<ConvertJSPrimitiveToUntaggedOrDeoptOp>());
      default:
        break;
    }
  }

  void ProcessDeoptimizeIf(OpIndex index, const DeoptimizeIfOp& deoptimize_if) {
    if (!deoptimize_if.negated) return;

    if (const ObjectIsOp* object_is =
            graph().Get(deoptimize_if.condition()).TryCast<ObjectIsOp>()) {
      if (object_is->kind == ObjectIsOp::Kind::kSmi) {
        state_t s = GetState(object_is->input());
        s.object_kind = ValueInformation::kSmiObject;
        SetState(object_is->input(), s);
        return;
      }
    }
  }

  void ProcessConvertJSPrimitiveToUntaggedOrDeopt(
      OpIndex index,
      const ConvertJSPrimitiveToUntaggedOrDeoptOp& convert_or_deopt) {
    OpIndex input_index = convert_or_deopt.input();
    (*result_)[index] = std::make_pair(input_index, GetState(input_index));

    // TODO: Gather some additional information.
  }

  void ProcessBranch(const BranchOp& branch, bool is_true) {
    const Operation& condition = graph().Get(branch.condition());
    if(const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
      if(comparison->kind == ComparisonOp::Kind::kUnsignedLessThan &&
          comparison->rep == RegisterRepresentation::Word32()) {
        if(is_true) {
          Bound upper_bound_for_left = ToBound(comparison->right());
          ValueInformation state_left{ValueInformation::ObjectKind::kAny, {}, upper_bound_for_left};

          Bound lower_bound_for_right = ToBound(comparison->left());
          ValueInformation state_right{ValueInformation::ObjectKind::kAny, lower_bound_for_right, {}};

          SetState(comparison->left(), state_left);
          SetState(comparison->right(), state_right);
        }
      }
    }
  }

  state_t MergeState(table_t::Key, base::Vector<const state_t> predecessors) {
    uint8_t object_kind = predecessors[0].object_kind;
    for (size_t i = 1; i < predecessors.size(); ++i) {
      object_kind |= predecessors[i].object_kind;
    }
    return ValueInformation{object_kind};
  }

  Bound ToBound(OpIndex index) {
    return Bound::Affine(1, index, 0);
  }

 private:
  SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>>* result_ =
      nullptr;
};

template <typename Next>
class CheckMinimizationReducer
    : public UniformReducerAdapter<CheckMinimizationReducer, Next> {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  using Adapter = UniformReducerAdapter<CheckMinimizationReducer, Next>;

  void Analyze() {
    ValueInformationAnalysis analysis(graph_, temp_zone_);

    analysis.Run(value_info_);

    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(ConvertJSPrimitiveToUntaggedOrDeopt)(
      OpIndex ig_index, const ConvertJSPrimitiveToUntaggedOrDeoptOp& op) {
    const std::pair<OpIndex, ValueInformation>* pinfo;
    if (value_info_.contains(ig_index, &pinfo)) {
      if (pinfo->first == op.input()) {
        const ValueInformation& info = pinfo->second;
        // Check if we can simplify this with the given information.
        using JSP = ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind;
        switch (op.from_kind) {
          case JSP::kNumberOrString: {
            if (info.object_kind == ValueInformation::kSmiObject) {
              // We can only have a Smi here, so we can simplify.
              return __ ConvertJSPrimitiveToUntagged(
                  __ MapToNewGraph(V<Smi>::Cast(op.input())),
                  ConvertJSPrimitiveToUntaggedOp::UntaggedKind::kArrayIndex,
                  ConvertJSPrimitiveToUntaggedOp::InputAssumptions::kSmi);
            }
            break;
          }
          default:
            break;
        }
      }
    }

    return Next::ReduceInputGraphConvertJSPrimitiveToUntaggedOrDeopt(ig_index,
                                                                     op);
  }

 private:
  const Graph& graph_{__ input_graph()};
  Zone* temp_zone_{__ phase_zone()};
  SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>> value_info_{
      temp_zone_, &graph_};
};
#endif

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
