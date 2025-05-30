// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_

#include "src/base/bits.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

// Affine represents terms of the form ax+b.
struct Affine {
  OpIndex x;
  int64_t a;
  int64_t b;

  Affine(OpIndex x) : x(x), a(1), b(0) {}
  Affine(int64_t b) : x(), a(0), b(b) {}
  Affine(int64_t a, OpIndex x, int64_t b) : x(x), a(a), b(b) {}

  template <typename T>
  Affine(V<T> x) : Affine(OpIndex(x)) {}

  void Print(std::ostream& stream) const {
    if (x.valid()) {
      if (a != 1) stream << a << "*";
      stream << "v" << x;
      if (b != 0) stream << "+" << b;
    } else {
      stream << b;
    }
  }
};

// Relation represents (in)equalities of the form (ax+b) op y where op is in {<,
// <=, = !=}.
struct Relation {
  enum Operator {
    kLTs,
    kLTu,
    kLEs,
    kLEu,
    kEQ,
    kNE,
    kTrue,
    kFalse,
    kDoesNotOverflow,
  };

  Affine lhs;
  OpIndex rhs;
  Operator op;

  Relation(Affine lhs, Operator op, OpIndex rhs) : lhs(lhs), rhs(rhs), op(op) {}

  static Relation True(const Affine& cond) {
    return {cond, Operator::kTrue, {}};
  }

  static Relation LTu(const Affine& lhs, OpIndex rhs) {
    return {lhs, Operator::kLTu, rhs};
  }

  std::optional<Relation> ReplaceWithRelation(OpIndex value,
                                              Relation relation) {
    // We cannot represent a relation on the rhs of another relation.
    if (rhs == value) return {};
    // This is not impacted.
    DCHECK_EQ(lhs.x, value);

    switch (op) {
      case kLTs:
      case kLTu:
      case kLEs:
      case kLEu:
      case kEQ:
      case kNE:
        // Cannot have a relation on the lhs of another relation.
        return {};
      case kTrue:
        return relation;
      case kFalse:
        // Cannot currently do this for all cases.
        return {};
      case kDoesNotOverflow:
        return {};
    }
  }

  std::optional<Relation> ReplaceWithAffine(OpIndex value, Affine aff) {
    // Case 1: x = py+q
    //        ax+b op rhs
    // = a(py+q)+b op rhs
    // =  apy+aq+b op rhs
    Affine result{aff.x};
    if (lhs.x == value) {
      if (base::bits::SignedMulOverflow64(lhs.a, aff.a, &result.a)) {
        return std::nullopt;
      }
      int64_t aq;
      if (base::bits::SignedMulOverflow64(lhs.a, aff.b, &aq)) {
        return std::nullopt;
      }
      if (base::bits::SignedAddOverflow64(aq, lhs.b, &result.b)) {
        return std::nullopt;
      }
      return Relation(result, op, rhs);
    }

    // TODO(nicohartmann): Support rhs values.
    DCHECK_NE(rhs, value);
    return std::nullopt;
  }

  bool HasUses(OpIndex value) const {
    DCHECK(value.valid());
    return (rhs == value) || (lhs.x == value);
  }

  void Print(std::ostream& stream) const {
    lhs.Print(stream);
    switch (op) {
      case kLTs:
        stream << " <s v" << rhs;
        break;
      case kLTu:
        stream << " <u v" << rhs;
        break;
      case kLEs:
        stream << " <=s v" << rhs;
        break;
      case kLEu:
        stream << " <=u v" << rhs;
        break;
      case kEQ:
        stream << " == v" << rhs;
        break;
      case kNE:
        stream << " != v" << rhs;
        break;
      case kTrue:
        stream << " is true";
        break;
      case kFalse:
        stream << " is false";
        break;
      case kDoesNotOverflow:
        stream << " does not overflow";
        break;
    }
  }
};

class Precondition {
 public:
  Relation relation;
  uint32_t impact = 1;
  base::SmallVector<Precondition*, 2> subsumes;

  Precondition* ReplaceUsesWithRelation(OpIndex value, Relation rel,
                                        Zone* zone) {
    if (!relation.HasUses(value)) return this;
    if (auto new_relation = relation.ReplaceWithRelation(value, rel)) {
      return zone->New<Precondition>(std::move(*new_relation));
    }
    return nullptr;
  }

  Precondition* ReplaceUsesWithAffine(OpIndex value, Affine aff, Zone* zone) {
    if (!relation.HasUses(value)) return this;
    if (auto new_relation = relation.ReplaceWithAffine(value, aff)) {
      return zone->New<Precondition>(std::move(*new_relation));
    }
    return nullptr;
  }

  void Print(std::ostream& stream, bool details = true) const {
    if (details) {
      stream << "0x" << std::hex << reinterpret_cast<uint64_t>(this) << std::dec
             << ": \x1B[32m";
    }
    relation.Print(stream);
    if (details) {
      stream << "\033[0m [" << impact;
      for (size_t i = 0; i < subsumes.size(); ++i) {
        stream << "|0x" << std::hex << reinterpret_cast<uint64_t>(subsumes[i])
               << std::dec;
      }
      stream << "]";
    }
  }
};

using PreconditionTable =
    SparseOpIndexSideTable<base::SmallVector<Precondition*, 4>>;

class PreconditionAnalysis : protected OperationMatcher {
 public:
  PreconditionAnalysis(const Graph& graph, PreconditionTable& result,
                       Zone* temp_zone)
      : OperationMatcher(graph),
        graph_(graph),
        result_(result),
        temp_zone_(temp_zone),
        preconditions_(graph_.op_id_count(), temp_zone, &graph_) {}

  void Run() {
    for (uint32_t processed = graph_.block_count(); processed > 0;
         --processed) {
      BlockIndex block_index = static_cast<BlockIndex>(processed - 1);

      const Block& block = graph_.Get(block_index);
      ProcessBlock(block);
    }

    USE(result_);
    USE(temp_zone_);
  }

  void PrintState(std::ostream& stream) {
    for (uint32_t b = 0; b < graph_.block_count(); ++b) {
      BlockIndex block_index = static_cast<BlockIndex>(b);
      const Block& block = graph_.Get(block_index);
      stream << block_index << ":\n";
      auto op_range = graph_.OperationIndices(block);
      for (auto it = op_range.begin(); it != op_range.end(); ++it) {
        OpIndex index = *it;
        const Operation& op = graph_.Get(index);

        const auto& pres = preconditions_[index];
        for (const Precondition* pre : pres) {
          stream << "  ";
          pre->Print(stream);
          stream << "\n";
        }
        stream << index << ": " << op.ToString() << "\n";
      }
      stream << "\n";
    }
  }

  void ProcessBlock(const Block& block) {
    auto op_range = graph_.OperationIndices(block);

    base::SmallVector<Precondition*, 4> preconditions;
    for (auto it = op_range.end(); it != op_range.begin();) {
      --it;
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);
      ProcessOperation(index, op, preconditions);
      preconditions_[index] = preconditions;
    }
  }

  void ProcessOperation(OpIndex index, const Operation& op,
                        base::SmallVector<Precondition*, 4>& preconditions) {
    switch (op.opcode) {
      case Opcode::kDeoptimizeIf: {
        const DeoptimizeIfOp& deoptimize_if = op.Cast<DeoptimizeIfOp>();
        Relation rel{deoptimize_if.condition(),
                     deoptimize_if.negated ? Relation::kTrue : Relation::kFalse,
                     {}};
        AddPrecondition(preconditions, rel, false);
        return;
      }
      case Opcode::kComparison: {
        const ComparisonOp& comparison = op.Cast<ComparisonOp>();
        switch (comparison.kind) {
          case ComparisonOp::Kind::kUnsignedLessThan:
            ReplaceWithRelation(
                preconditions, index,
                Relation::LTu(comparison.left(), comparison.right()));
            Minimize(preconditions);
            return;
          default:
            break;
        }
        break;
      }
      case Opcode::kWordBinopDeoptOnOverflow: {
        const WordBinopDeoptOnOverflowOp& binop =
            op.Cast<WordBinopDeoptOnOverflowOp>();
        if (binop.rep == WordRepresentation::Word32()) {
          switch (binop.kind) {
            case WordBinopDeoptOnOverflowOp::Kind::kSignedAdd: {
              int32_t constant;
              if (MatchIntegralWord32Constant(binop.right(), &constant)) {
                const Affine aff{1, OpIndex(binop.left()), constant};
                ReplaceWithAffine(preconditions, index, aff);
                Relation rel{aff, Relation::kDoesNotOverflow, {}};
                AddPrecondition(preconditions, rel);
                return;
              }
              break;
            }
            default:
              break;
          }
        }
        break;
      }
      default:
        break;
    }

    if (op.outputs_rep().size() > 0) {
      WipeUses(preconditions, index);
    }
  }

  void ReplaceWithRelation(base::SmallVector<Precondition*, 4>& preconditions,
                           OpIndex value, Relation relation) {
    for (size_t i = 0; i < preconditions.size();) {
      preconditions[i] = preconditions[i]->ReplaceUsesWithRelation(
          value, relation, temp_zone_);
      if (preconditions[i] == nullptr) {
        preconditions.erase(preconditions.begin() + i);
      } else {
        ++i;
      }
    }
  }

  void ReplaceWithAffine(base::SmallVector<Precondition*, 4>& preconditions,
                         OpIndex value, Affine affine) {
    for (size_t i = 0; i < preconditions.size();) {
      preconditions[i] =
          preconditions[i]->ReplaceUsesWithAffine(value, affine, temp_zone_);
      if (preconditions[i] == nullptr) {
        preconditions.erase(preconditions.begin() + i);
      } else {
        ++i;
      }
    }
  }

  void WipeUses(base::SmallVector<Precondition*, 4>& preconditions,
                OpIndex value) {
    for (size_t i = 0; i < preconditions.size();) {
      if (preconditions[i]->relation.HasUses(value)) {
        preconditions.erase(preconditions.begin() + i);
      } else {
        ++i;
      }
    }
  }

  void Minimize(base::SmallVector<Precondition*, 4>& preconditions) {
    for (size_t i = 0; i < preconditions.size(); ++i) {
      const auto& pi = preconditions[i];
      switch (pi->relation.op) {
        case Relation::kDoesNotOverflow:
          // TODO(nicohartmann): This might only be true for overflowing
          // addition of growing values.
          [[fallthrough]];
        case Relation::kLTu: {
          const auto& li = pi->relation.lhs;
          base::SmallVector<size_t, 4> subs;
          int64_t result_b = li.b;

          for (size_t k = i + 1; k < preconditions.size(); ++k) {
            // Check for subsumption for now.
            const auto& pk = preconditions[k];
            if (pi->relation.op == pk->relation.op &&
                pi->relation.rhs == pk->relation.rhs) {
              // Check for (ax+b < y) and (ax+c < y).
              const auto& lk = pk->relation.lhs;
              if (li.x == lk.x && li.a == lk.a) {
                result_b = std::max(result_b, lk.b);
                subs.push_back(k);
              }
            }
          }

          if (subs.size() > 0) {
            // Replace all subs from last to first.
            Relation result_rel = pi->relation;
            result_rel.lhs.b = result_b;
            Precondition* result = New(result_rel);
            result->subsumes.push_back(pi);
            result->impact = pi->impact;

            for (auto it = subs.rbegin(); it != subs.rend(); ++it) {
              Precondition* p = preconditions[*it];
              result->subsumes.push_back(p);
              result->impact += p->impact;
              preconditions.erase(preconditions.begin() + *it);
            }

            // Replace the original one with the new one.
            preconditions[i] = result;
          }
          break;
        }
        default:
          break;
      }
    }
  }

  void AddPrecondition(base::SmallVector<Precondition*, 4>& preconditions,
                       Relation relation, bool run_minimization = true) {
    Precondition* p = New(relation);
    preconditions.push_back(p);
    if (run_minimization) Minimize(preconditions);
  }

  Precondition* New(Relation relation) {
    return temp_zone_->New<Precondition>(relation);
  }

 private:
  const Graph& graph_;
  PreconditionTable& result_;
  Zone* temp_zone_;

  FixedOpIndexSidetable<base::SmallVector<Precondition*, 4>> preconditions_;
};

template <typename Next>
class PreconditionOptimizationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  void Analyze() {
    PreconditionAnalysis analysis(graph_, preconditions_, __ phase_zone());
    analysis.Run();
    analysis.PrintState(std::cout);

    Next::Analyze();
  }

 private:
  const Graph& graph_{__ input_graph()};
  PreconditionTable preconditions_{__ phase_zone(), &graph_};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_
