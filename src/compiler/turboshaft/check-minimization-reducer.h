// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_

#include <compare>

#include "src/compiler/turboshaft/analysis-base.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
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

  std::string ToString() const {
    std::stringstream stream;
    Print(stream);
    return stream.str();
  }

  bool operator==(const Constraint& other) const V8_NOEXCEPT {
    return intp == other.intp && x == other.x && a == other.a &&
           op == other.op && y == other.y && b == other.b;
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

inline std::ostream& operator<<(std::ostream& stream,
                                const Constraint& constraint) {
  constraint.Print(stream);
  return stream;
}

class ConstraintSystem {
 public:
  static constexpr bool kEnableTrace = DEBUG_BOOL;

  enum ConstraintState {
    kUnknown,
    kAlwaysTrue,
    kAlwaysFalse,
  };

  explicit ConstraintSystem(Zone* zone) : constraints_(zone), zone_(zone) {}

  ConstraintSystem(const ConstraintSystem& other) V8_NOEXCEPT
      : constraints_(other.constraints_),
        zone_(other.zone_) {}
  ConstraintSystem& operator=(const ConstraintSystem& other) V8_NOEXCEPT {
    constraints_ = other.constraints_;
    zone_ = other.zone_;
    return *this;
  }

  ConstraintState Add(ConstraintInterpretation intp, OptionalOpIndex x,
                      uint64_t a, ConstraintOperator op, OptionalOpIndex y,
                      uint64_t b) {
    Constraint constraint{intp, x, a, op, y, b};
    if (kEnableTrace) {
      std::cout << "[CS] Add: " << std::setw(20) << constraint.ToString();
    }
    constraint = Canonicalize(constraint);
    ConstraintState state = Test(constraint);
    if (kEnableTrace) {
      std::cout << "\n";
    }
    if (state == ConstraintState::kAlwaysTrue) return state;
    constraints_.push_back(constraint);
    return state;
  }

  Constraint Canonicalize(Constraint constraint) const {
    auto CanonicalizeImpl = [&](OptionalOpIndex& v, uint64_t& u) {
      for (const auto& c : constraints_) {
        if (c.intp != constraint.intp) continue;
        if (c.op == ConstraintOperator::kEQ) {
          if (c.x == v && c.y.value_or_invalid().id() < v.value().id()) {
            // (v + u) and (v + a = y + b) ==> (y + b - a) + u
            // TODO(nicohartmann): Check for overflow.
            v = c.y;
            u += c.b;
            u -= c.a;
            if (kEnableTrace) {
              std::cout << " | " << c << "\n[CS]      " << std::setw(20)
                        << constraint.ToString();
            }
          } else if (c.y == v && c.x.value_or_invalid().id() < v.value().id()) {
            // (v + u) and (x + a = v + b) ==> (x + a - b) + u
            v = c.x;
            u += c.a;
            u -= c.b;
            if (kEnableTrace) {
              std::cout << " | " << c << "\n[CS]      " << std::setw(20)
                        << constraint.ToString();
            }
          }
        }
      }
    };
    if (constraint.x.has_value()) CanonicalizeImpl(constraint.x, constraint.a);
    if (constraint.y.has_value()) CanonicalizeImpl(constraint.y, constraint.b);
    return constraint;
  }

  ConstraintState Test(const Constraint& constraint) const {
    // TODO(nicohartmann): Generalize potentially, for now focus on
    // inequalities.
    if (constraint.op != ConstraintOperator::kLT &&
        constraint.op != ConstraintOperator::kLE) {
      return ConstraintState::kUnknown;
    }

    for (const auto& c : constraints_) {
      if (c.intp != constraint.intp) continue;
      if (c.x == constraint.x && c.y == constraint.y) {
        // cx + ca < cy + cb => x + a < y + b iff (cb - ca <= b - a) iff (cb + a
        // <= b + ca)
        // TODO(nicohartmann): Overflow checked.
        if (c.b + constraint.a <= constraint.b + c.a) {
          // if (c.b - c.a <= constraint.b - constraint.a) {
          if (kEnableTrace) {
            std::cout << " | " << c << "\n[CS]                         TRUE";
          }
          return ConstraintState::kAlwaysTrue;
        }
      }
    }
    return ConstraintState::kUnknown;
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
    ConstraintSystem* result = Create(constraints[0]->zone());
    // We only keep stuff that exists in all predecessors.
    for (const Constraint& c : constraints[0]->constraints_) {
      bool in_all = true;
      for (size_t i = 1; i < constraints.size(); ++i) {
        if (!constraints[i]->Contains(c)) {
          in_all = false;
          break;
        }
      }
      if (in_all) result->Add(c.intp, c.x, c.a, c.op, c.y, c.b);
    }
    return result;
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
  bool Contains(const Constraint& constraint) const {
    for (const auto& c : constraints_) {
      if (c == constraint) return true;
    }
    return false;
  }

  ZoneVector<Constraint> constraints_;
  Zone* zone_;
};

struct GraphTransformation {
  enum class Kind {
    kNone,
    kRemove,
  };

  Kind kind;

  GraphTransformation() : kind(Kind::kNone) {}

  explicit GraphTransformation(Kind kind) : kind(kind) {}

  static GraphTransformation Remove() {
    return GraphTransformation{Kind::kRemove};
  }
};

class ConstraintAnalysis {
 public:
  ConstraintAnalysis(const Graph& graph,
                     SparseOpIndexSideTable<GraphTransformation>& results,
                     Zone* zone)
      : graph_(graph),
        constraints_(graph.op_id_count(), zone, &graph_),
        block_exit_constraints_(graph.block_count(), zone),
        results_(results),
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
        branch_target_ = is_true;
        current_op_index_ = graph_.Index(*branch);
        current_operation_ = branch;
        ProcessBranch(*branch, is_true);
        branch_target_.reset();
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
      current_op_index_ = *it;
      constraints_[current_op_index_] = current_constraints_;
      current_operation_ = &graph_.Get(current_op_index_);
      ProcessOperation(current_op_index_, *current_operation_);
    }

    // Store block snapshot.
    // TODO(nicohartmann): Combine with previous snapshot?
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
            uint64_t lhs_constant;
            if (matcher_.MatchIntegralWordConstant(binop.left(), binop.rep,
                                                   &lhs_constant)) {
              Add(intp, index, 0, ConstraintOperator::kEQ, {},
                  (lhs_constant + rhs_constant));
            } else {
              Add(intp, index, 0, ConstraintOperator::kEQ, binop.left(),
                  rhs_constant);
            }
            return;
          }
        }
        break;
      }
      case Opcode::kDeoptimizeIf: {
        const DeoptimizeIfOp& deoptimize_if = operation.Cast<DeoptimizeIfOp>();
        const Operation& condition = graph_.Get(deoptimize_if.condition());
        if (deoptimize_if.negated) {
          const auto state = CheckAndAddCondition(condition);
          switch (state) {
            case ConstraintSystem::kUnknown:
              // We cannot do anything.
              break;
            case ConstraintSystem::kAlwaysTrue:
              // We can remove this DeoptimizeIf.
              results_[index] = GraphTransformation::Remove();
              break;
            case ConstraintSystem::kAlwaysFalse:
              break;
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
          Add(ConstraintInterpretation::kUint32, comparison->left(), 0,
              ConstraintOperator::kLT, comparison->right(), 0);
        }
      }
    }
  }

  uint64_t SimplifyConstant(OptionalOpIndex& v,
                            RegisterRepresentation rep) const {
    if (!v.has_value()) return 0;
    if (!rep.IsWord()) return 0;
    uint64_t constant;
    if (matcher_.MatchIntegralWordConstant(v.value(), WordRepresentation(rep),
                                           &constant)) {
      v = OptionalOpIndex::Nullopt();
      return constant;
    }
    return 0;
  }

  ConstraintSystem::ConstraintState CheckAndAddCondition(
      const Operation& condition) {
    if (const ComparisonOp* comparison = condition.TryCast<ComparisonOp>()) {
      if (comparison->kind == ComparisonOp::Kind::kUnsignedLessThan &&
          comparison->rep == RegisterRepresentation::Word32()) {
        return Add(ConstraintInterpretation::kUint32, comparison->left(), 0,
                   ConstraintOperator::kLT, comparison->right(), 0);
      }
    }
    return ConstraintSystem::ConstraintState::kUnknown;
  }

  ConstraintSystem::ConstraintState Add(ConstraintInterpretation intp,
                                        OptionalOpIndex x, uint64_t a,
                                        ConstraintOperator op,
                                        OptionalOpIndex y, uint64_t b) {
    switch (intp) {
      case ConstraintInterpretation::kInt32:
      case ConstraintInterpretation::kUint32:
        a += SimplifyConstant(x, RegisterRepresentation::Word32());
        b += SimplifyConstant(y, RegisterRepresentation::Word32());
        break;
      case ConstraintInterpretation::kInt64:
      case ConstraintInterpretation::kUint64:
        a += SimplifyConstant(x, RegisterRepresentation::Word64());
        b += SimplifyConstant(y, RegisterRepresentation::Word64());
        break;
    }
    if constexpr (ConstraintSystem::kEnableTrace) {
      if (branch_target_) {
        std::cout << "Branch "
                  << (*branch_target_ ? "TRUE on  [" : "FALSE on [")
                  << current_op_index_ << "]: " << *current_operation_ << "\n";
      } else {
        std::cout << "[CS] ";
        cs().Print(std::cout, "\n[CS] ");
        std::cout << "\n[" << current_op_index_ << "]: " << *current_operation_
                  << "\n";
      }
    }
    return cs().Add(intp, x, a, op, y, b);
  }

  ConstraintSystem& cs() {
    DCHECK_NOT_NULL(current_constraints_);
    return *current_constraints_;
  }

 private:
  const Graph& graph_;
  ConstraintSystem* current_constraints_ = nullptr;
  // NOTE: constraints_[idx] describes the constraints before operation idx.
  FixedOpIndexSidetable<const ConstraintSystem*> constraints_;
  FixedBlockSidetable<const ConstraintSystem*> block_exit_constraints_;
  SparseOpIndexSideTable<GraphTransformation>& results_;
  OperationMatcher matcher_;
  Zone* zone_;
  OpIndex current_op_index_;
  const Operation* current_operation_ = nullptr;
  std::optional<bool> branch_target_ = {};
};

template <typename Next>
class CheckMinimizationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  void Analyze() {
    ConstraintAnalysis analysis(graph_, transformations_, temp_zone_);
    analysis.Run();
    Next::Analyze();
  }

  V<None> REDUCE_INPUT_GRAPH(DeoptimizeIf)(V<None> ig_index,
                                           const DeoptimizeIfOp& op) {
    const GraphTransformation* transformation;
    if (transformations_.contains(ig_index, &transformation)) {
      if (transformation->kind == GraphTransformation::Kind::kRemove) {
        // UNREACHABLE();
        if (ConstraintSystem::kEnableTrace) {
          std::cout << "Removing [" << ig_index << "]: " << op << "\n";
        }
        return V<None>::Invalid();
      }
    }
    return Next::ReduceInputGraphDeoptimizeIf(ig_index, op);
  }

 private:
  const Graph& graph_{__ input_graph()};
  Zone* temp_zone_{__ phase_zone()};
  SparseOpIndexSideTable<GraphTransformation> transformations_{temp_zone_,
                                                               &graph_};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
