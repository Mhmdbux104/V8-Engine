// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_

#include <compare>

#include "src/base/bits.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

/*
enum ConstraintMode : uint8_t {
  kConstantUpperBound,
  kValueUpperBound,
  kOverflowBound,
};
enum Signedness : uint8_t {
  kSigned,
  kUnsigned,
};

DEFINE_MULTI_SWITCH_INTEGRAL(ConstraintMode, 4)
DEFINE_MULTI_SWITCH_INTEGRAL(Signedness, 2)

namespace detail {
template<typename Data>
struct ConstraintDataHolder {
  Data data;
};

template<>
struct ConstraintDataHolder<void> {};
}  // namespace detail



template<typename ConstraintData = void>
class System {
 public:
  // Constraint for an OpIndex `x` describes constraints
  //  a*x+b < y where y is either a constant, another value or an overflow
bound. struct Constraint : public detail::ConstraintDataHolder<ConstraintData> {
    int64_t a;
    int64_t b;
    union Y {
      int64_t c;
      OpIndex v;

      Y() : v() {}
    };
    Y y;
    ConstraintMode mode;
    WordRepresentation rep;
    Signedness sig;
  };
  static_assert(sizeof(Constraint) == 4 * sizeof(int64_t));

  // Equality for an OpIndex `y` describes the equality
  // a*x+b = y where x=invalid, a=0 if y is a constant b.
  struct Equality {
    int64_t a;
    int64_t b;
    OpIndex x;
    WordRepresentation rep;
  };

  System(Zone* zone) : constraints_(zone), equalities_(zone), zone_(zone) {}

  void AddConstraint(int64_t a, OpIndex x, int64_t b, Constraint::Y y,
ConstraintMode mode, WordRepresentation rep, Signedness sig,
detail::ConstraintDataHolder<ConstraintData> d = {}) { auto it =
constraints_.find(x); if(it == constraints_.end()) { auto emplaced =
constraints_.try_emplace(x, SmallZoneVector<Constraint, 2>{zone_});
      DCHECK(emplaced.second);
      it = emplaced.first;
    }

    auto& x_cs = it->second;

    // TODO: Handle multiple constraints.
    x_cs.emplace_back(d, a, b, y, mode, rep, sig);
  }

  void AddEquality(int64_t a, OpIndex x, int64_t b, OpIndex y,
WordRepresentation rep) { auto emplaced = equalities_.try_emplace(y, Equality{a,
b, x, rep}); DCHECK(emplaced.second);

    auto& y_e = emplaced.first;
    USE(y_e);

    DCHECK_LT(x, y);

    // We check all uses of `y` and replace them with `ax+b` where possible.
    auto it_y = constraints_.find(y);
    if(it_y != constraints_.end()) {
      // Insert an entry for x-constraint to avoid iterator invalidation later.
      auto it_x = constraints_.find(x);
      if(it_x == constraints_.end()) {
        auto emplaced2 = constraints_.try_emplace(x, SmallZoneVector<Constraint,
2>{zone_}); DCHECK(emplaced2.second);
        // Regrab the iterator because it might have been invalidated due to
rehashing. it_y = constraints_.find(y);
      }
      SmallZoneVector<Constraint, 2>& x_cs = it_x->second;

      auto& y_cs = it_y->second;
      for(auto it = y_cs.begin(); it != y_cs.end(); ) {
        // Now, because x1 = a2*x2*b2, turn a1*x1+b1 < y1 into a1*a2*x2+a1*b2+b1
< y1.

        int32_t r_a;
        if(base::bits::SignedMulOverflow32(static_cast<int32_t>(it->a),
static_cast<int32_t>(a), &r_a)) { ++it; continue; } int32_t r_b;
        if(base::bits::SignedMulOverflow32(static_cast<int32_t>(it->a),
static_cast<int32_t>(b), &r_b)) { ++it; continue; }
        if(base::bits::SignedAddOverflow32(static_cast<int32_t>(it->b),
static_cast<int32_t>(r_b), &r_b)) { ++it; continue; }
        // Add a new constraint based on x2.
        x_cs.emplace_back(*it, r_a, r_b, it->y, it->mode, it->rep, it->sig);
        // And wipe the old one.
        it = y_cs.erase(it);
      }
    }

    // TODO: Normalize.
  }

  void Print(std::ostream& stream) const {
    for(const auto& [x, cs] : constraints_) {
      for(const auto& c : cs) {
        PrintConstraint(stream, x, c);
        stream << "\n";
      }
    }
    for(const auto& [y, e] : equalities_) {
      PrintEquality(stream, y, e);
      stream << "\n";
    }
  }

 private:
  void PrintConstraint(std::ostream& stream, OpIndex x, const Constraint& c)
const {
    // +...a vx... + ...b < vy...
    if (c.a == 0) {
      stream << "          ";
    } else if (c.a == 1) {
      DCHECK(x.valid());
      stream << "     v" << std::setw(4) << std::left << x.id();
    } else {
      DCHECK(x.valid());
      stream << std::setw(4) << std::right << c.a << "*v" << std::setw(4)
             << std::left << x.id();
    }

    if (c.b == 0) {
      stream << "     ";
    } else if (c.b > 0) {
      stream << "+" << std::setw(4) << std::right << c.b;
    } else {
      stream << "-" << std::setw(4) << std::right << (-c.b);
    }
    switch(multi(c.mode, c.rep, c.sig)) {
      case multi(kValueUpperBound, WordRepresentation::Word32(), kUnsigned): {
        stream << " < v" << std::setw(4) << std::left << c.y.v.id() << " (32 bit
unsigned)"; break;
      }
      default:
        break;
    }
    // stream << op << " v" << y.id();
  }

  void PrintEquality(std::ostream& stream, OpIndex y, const Equality& e) const {
    // +...a vx... + ...b < vy...
    if (e.a == 0) {
      stream << "          ";
    } else if (e.a == 1) {
      DCHECK(e.x.valid());
      stream << "     v" << std::setw(4) << std::left << e.x.id();
    } else {
      DCHECK(e.x.valid());
      stream << std::setw(4) << std::right << e.a << "*v" << std::setw(4)
             << std::left << e.x.id();
    }

    if (e.b == 0) {
      stream << "     ";
    } else if (e.b > 0) {
      stream << "+" << std::setw(4) << std::right << e.b;
    } else {
      stream << "-" << std::setw(4) << std::right << (-e.b);
    }

    stream << " = v" << std::setw(4) << std::left << y.id()
      << (e.rep == WordRepresentation::Word32() ? " (32 bit)" : " (64 bit)");
  }

  ZoneAbslFlatHashMap<OpIndex, SmallZoneVector<Constraint, 2>> constraints_;
  ZoneAbslFlatHashMap<OpIndex, Equality> equalities_;
  Zone* zone_;
};
*/

// ax+b < y
struct AffineInequality {
  int64_t a;
  int64_t b;
  OpIndex x;
  OpIndex y;

  void Print(std::ostream& stream, const char op, int indentation) const {
    const std::string indent(indentation, ' ');
    stream << indent;
    // +...a vx... + ...b < vy...
    if (a == 0) {
      stream << "            ";
    } else if (a == 1) {
      DCHECK(x.valid());
      stream << "      v" << std::setw(4) << std::left << x.id() << " ";
    } else {
      DCHECK(x.valid());
      stream << std::setw(5) << std::right << a << " v" << std::setw(4)
             << std::left << x.id() << " ";
    }

    if (b == 0) {
      stream << "       ";
    } else if (b > 0) {
      stream << "+ " << std::setw(4) << std::right << b << " ";
    } else {
      stream << "- " << std::setw(4) << std::right << (-b) << " ";
    }
    stream << op << " v" << y.id();
  }
};

struct AffineSystem {
  std::vector<AffineInequality> lt;
  std::vector<AffineInequality> eq;

  void add_lt(int64_t a, OpIndex x, int64_t b, OpIndex y) {
    add_lt(AffineInequality{a, b, x, y});
  }

  void add_lt(const AffineInequality& aff) {
    // Check if we can canonicalize this formula.
    AffineInequality canonical;
    for (size_t i = 0; i < eq.size(); ++i) {
      if (Canonicalize(aff, eq[i], canonical)) {
        lt.push_back(canonical);
        return;
      }
    }
    lt.push_back(aff);
  }

  void add_eq(int64_t a, OpIndex x, int64_t b, OpIndex y) {
    eq.emplace_back(a, b, x, y);

    // Check if we can canoncialize some formulas.
    AffineInequality canonical;
    for (size_t i = 0; i < lt.size(); ++i) {
      if (Canonicalize(lt[i], eq[eq.size() - 1], canonical)) {
        lt[i] = canonical;
      }
    }
  }

  void canonicalize_lt(AffineInequality& aff) const {
    AffineInequality canonical;
    for (size_t i = 0; i < eq.size(); ++i) {
      if (Canonicalize(aff, eq[i], canonical)) {
        aff = canonical;
        return;
      }
    }
  }

  bool is_lt_satisfied(const AffineInequality& aff) const {
    return is_lt_satisfied(aff.a, aff.x, aff.b, aff.y);
  }

  bool is_lt_satisfied(int64_t a, OpIndex x, int64_t b, OpIndex y) const {
    for (size_t lt_index = 0; lt_index < lt.size(); ++lt_index) {
      const AffineInequality& l = lt[lt_index];
      if (l.a == a && l.x == x && b <= l.b && l.y == y) {
        return true;
      }
    }

    return false;
  }

  bool Canonicalize(const AffineInequality& l, const AffineInequality& e,
                    AffineInequality& result) const {
    if (l.x != e.y) return false;
    result.x = e.x;
    result.y = l.y;
    if (base::bits::SignedMulOverflow64(l.a, e.a, &result.a)) {
      return false;
    }
    int64_t temp;
    if (base::bits::SignedMulOverflow64(l.a, e.b, &temp)) {
      return false;
    }
    if (base::bits::SignedAddOverflow64(temp, l.b, &result.b)) {
      return false;
    }
    return true;
  }

  void Print(std::ostream& stream, int indentation = 0) const {
    for (const AffineInequality& a : lt) {
      a.Print(stream, '<', indentation);
      stream << "\n";
    }
    for (const AffineInequality& a : eq) {
      a.Print(stream, '=', indentation);
      stream << "\n";
    }
  }
};

struct GraphTransformation {
  enum class TransformationKind {
    kRemove,
    kInsertBefore,
    kReplace,
  };

  enum class OperationKind {
    kNone,
    kDeoptimizeIfNot,
  };

  OpIndex at_index;
  TransformationKind transformation_kind;
  OperationKind operation_kind;
  AffineInequality affine_inequality;

  GraphTransformation() {}

  GraphTransformation(OpIndex at_index, TransformationKind transformation_kind,
                      OperationKind operation_kind = OperationKind::kNone,
                      AffineInequality affine_inequality = {})
      : at_index(at_index),
        transformation_kind(transformation_kind),
        operation_kind(operation_kind),
        affine_inequality(affine_inequality) {
    DCHECK_EQ(transformation_kind == TransformationKind::kRemove,
              operation_kind == OperationKind::kNone);
  }

  void Print(std::ostream& stream) const {
    switch (transformation_kind) {
      case TransformationKind::kInsertBefore:
        stream << "Insert before " << at_index << ": ";
        break;
      case TransformationKind::kRemove:
        stream << "Remove at " << at_index;
        break;
      case TransformationKind::kReplace:
        stream << "Replace " << at_index << " with: ";
        break;
      default:
        UNIMPLEMENTED();
    }

    switch (operation_kind) {
      case OperationKind::kNone:
        DCHECK_EQ(transformation_kind, TransformationKind::kRemove);
        break;
      case OperationKind::kDeoptimizeIfNot:
        stream << "DeoptimizeIfNot(";
        affine_inequality.Print(stream, '<', 0);
        stream << ")";
        break;
      default:
        UNIMPLEMENTED();
    }
  }
};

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
  OpIndex latest_position;
  uint32_t impact = 1;
  base::SmallVector<Precondition*, 2> subsumes;
  bool is_satisfied =
      false;  // This will be set when emitting additional operation.

  Precondition(Relation relation, OpIndex latest_position)
      : relation(std::move(relation)), latest_position(latest_position) {}

  Precondition* ReplaceUsesWithRelation(OpIndex value, Relation rel,
                                        Zone* zone) {
    if (!relation.HasUses(value)) return this;
    if (auto new_relation = relation.ReplaceWithRelation(value, rel)) {
      return zone->New<Precondition>(std::move(*new_relation), latest_position);
    }
    return nullptr;
  }

  Precondition* ReplaceUsesWithAffine(OpIndex value, Affine aff, Zone* zone) {
    if (!relation.HasUses(value)) return this;
    if (auto new_relation = relation.ReplaceWithAffine(value, aff)) {
      return zone->New<Precondition>(std::move(*new_relation), latest_position);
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

using Postcondition = Precondition;

using PostconditionTable =
    SparseOpIndexSideTable<base::SmallVector<Postcondition*, 4>>;

class PostconditionAnalysis : protected OperationMatcher {
  // using Sys = System<void>;
 public:
  PostconditionAnalysis(const Graph& graph,
                        std::vector<GraphTransformation>& result,
                        Zone* temp_zone)
      : OperationMatcher(graph),
        graph_(graph),
        result_(result),
        temp_zone_(temp_zone),
        postconditions_(graph_.op_id_count(), temp_zone, &graph_)
  /*, system_(temp_zone)*/
  {}

  void Run() {
    for (uint32_t processed = 0; processed < graph_.block_count();
         ++processed) {
      BlockIndex block_index = static_cast<BlockIndex>(processed);

      const Block& block = graph_.Get(block_index);
      ProcessBlock(block);

      USE(result_);
      USE(temp_zone_);
    }

    /*
        std::cout << "=== NEW SYSTEM ===\n"
                    "==================\n";
        system_.Print(std::cout);

        std::cout << "==================\n";
    */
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

        stream << index << ": " << op.ToString() << "\n";
        const auto& postconditions = postconditions_[index];
        postconditions.Print(stream, 2);
      }
      stream << "\n";
    }
  }

  void ProcessBlock(const Block& block) {
    auto op_range = graph_.OperationIndices(block);

    AffineSystem postconditions;
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);
      ProcessOperation(index, op, postconditions);
      postconditions_[index] = postconditions;
    }
  }

  AffineInequality GetInequalityFromComparison(
      const ComparisonOp* comparison,
      const AffineSystem& postconditions) const {
    AffineInequality aff;
    aff.a = 1;
    aff.x = static_cast<OpIndex>(comparison->left());
    aff.b = 0;
    aff.y = static_cast<OpIndex>(comparison->right());
    postconditions.canonicalize_lt(aff);
    return aff;
  }

  void ProcessOperation(OpIndex index, const Operation& op,
                        AffineSystem& postconditions) {
    // Check if we have a transformation on this operation already.
    auto tf_it = std::lower_bound(result_.begin(), result_.end(), index,
                                  [](const GraphTransformation& tf, OpIndex i) {
                                    return tf.at_index < i;
                                  });
    GraphTransformation* tf = nullptr;
    if (tf_it != result_.end() && tf_it->at_index.id() == index.id()) {
      // We allow only one transformation per operation for now.
      DCHECK_IMPLIES((tf_it + 1) != result_.end(),
                     (tf_it + 1)->at_index > index);
      tf = &(*tf_it);
      switch (tf->transformation_kind) {
        case GraphTransformation::TransformationKind::kInsertBefore: {
          switch (tf->operation_kind) {
            case GraphTransformation::OperationKind::kDeoptimizeIfNot: {
              postconditions.add_lt(tf->affine_inequality);
              break;
            }
            default:
              UNIMPLEMENTED();
          }
          break;
        }
        default:
          UNIMPLEMENTED();
      }
    }

    switch (op.opcode) {
      case Opcode::kDeoptimizeIf: {
        const DeoptimizeIfOp& deoptimize_if = op.Cast<DeoptimizeIfOp>();
        if (const ComparisonOp* comparison =
                graph_.Get(deoptimize_if.condition()).TryCast<ComparisonOp>()) {
          if (comparison->kind == ComparisonOp::Kind::kUnsignedLessThan) {
            if (deoptimize_if.negated) {
              const AffineInequality aff =
                  GetInequalityFromComparison(comparison, postconditions);

              /*
                   WordRepresentation rep = WordRepresentation(comparison->rep);
                   Sys::Constraint::Y y;
                   // y.v = aff.y;
                   // system_.AddConstraint(aff.a, aff.x, aff.b, y,
                 ConstraintMode::kValueUpperBound,
                   //   rep, Signedness::kUnsigned);
                   y.v = comparison->right();
                   system_.AddConstraint(1, comparison->left(), 0, y,
                 ConstraintMode::kValueUpperBound, rep, Signedness::kUnsigned);
               */

              if (postconditions.is_lt_satisfied(aff)) {
                if (tf) {
                  DCHECK(
                      tf->transformation_kind ==
                      GraphTransformation::TransformationKind::kInsertBefore);
                  // Turn this into a replace.
                  tf->transformation_kind =
                      GraphTransformation::TransformationKind::kReplace;
                  return;
                } else {
                  // Otherwise remove it.
                  result_.emplace(
                      tf_it, index,
                      GraphTransformation::TransformationKind::kRemove);
                  return;
                }
              } else {
                postconditions.add_lt(aff);
              }
              return;
            }
          }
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
                /*
                system_.AddEquality(1, binop.left(), constant, index,
                binop.rep); Sys::Constraint::Y y; y.v = index;
                system_.AddConstraint(1, binop.left(), constant, y,
                ConstraintMode::kOverflowBound, binop.rep, Signedness::kSigned);
                */

                postconditions.add_eq(1, binop.left(), constant, index);
                // postconditions.add_lt(1, binop.left(), constant, )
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
  }

  /*
    void AddPostcondition(base::SmallVector<Postcondition*, 4>& postconditions,
      Relation relation, OpIndex position) {
      Postcondition* p = New(relation, position);
      postconditions.push_back(p);
    }

    Postcondition* New(Relation relation, OpIndex position) {
      return temp_zone_->New<Postcondition>(relation, position);
    }
  */

 private:
  const Graph& graph_;
  std::vector<GraphTransformation>& result_;
  Zone* temp_zone_;

  FixedOpIndexSidetable<AffineSystem> postconditions_;

  // Sys system_;
};

using PreconditionTable =
    SparseOpIndexSideTable<base::SmallVector<Precondition*, 4>>;

class PreconditionAnalysis : protected OperationMatcher {
 public:
  PreconditionAnalysis(const Graph& graph,
                       std::vector<GraphTransformation>& result,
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

    // Let's try to compute some graph transformations.
    std::sort(all_preconditions_.begin(), all_preconditions_.end(),
              [](Precondition* lhs, Precondition* rhs) {
                return lhs->latest_position < rhs->latest_position;
              });
    for (Precondition* p : all_preconditions_) {
      if (p->is_satisfied) continue;
      if (p->impact <= 1) continue;
      if (p->relation.op == Relation::kLTu) {
        GraphTransformation transformation;
        transformation.at_index = p->latest_position;
        transformation.transformation_kind =
            GraphTransformation::TransformationKind::kInsertBefore;
        transformation.operation_kind =
            GraphTransformation::OperationKind::kDeoptimizeIfNot;
        transformation.affine_inequality =
            AffineInequality{.a = p->relation.lhs.a,
                             .b = p->relation.lhs.b,
                             .x = p->relation.lhs.x,
                             .y = p->relation.rhs};
        result_.push_back(transformation);
        MarkAsSatisfied(p);
      }
    }
  }

  void MarkAsSatisfied(Precondition* p) {
    if (p->is_satisfied) return;
    p->is_satisfied = true;
    for (Precondition* sub : p->subsumes) MarkAsSatisfied(sub);
  }

  void ProcessOperation(OpIndex index, const Operation& op,
                        base::SmallVector<Precondition*, 4>& preconditions) {
    switch (op.opcode) {
      case Opcode::kDeoptimizeIf: {
        const DeoptimizeIfOp& deoptimize_if = op.Cast<DeoptimizeIfOp>();
        Relation rel{deoptimize_if.condition(),
                     deoptimize_if.negated ? Relation::kTrue : Relation::kFalse,
                     {}};
        AddPrecondition(preconditions, rel, index, false);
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
      case Opcode::kWordBinop: {
        const WordBinopOp& binop = op.Cast<WordBinopOp>();
        if (binop.rep == WordRepresentation::Word32()) {
          if (binop.kind == WordBinopOp::Kind::kAdd) {
            int32_t constant;
            if (MatchIntegralWord32Constant(binop.right(), &constant)) {
              const Affine aff{1, OpIndex(binop.left()), constant};
              ReplaceWithAffine(preconditions, index, aff);
              return;
            }
          }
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
                AddPrecondition(preconditions, rel, index);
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
            Precondition* result = New(result_rel, pi->latest_position);
            result->subsumes.push_back(pi);
            result->impact = pi->impact;

            for (auto it = subs.rbegin(); it != subs.rend(); ++it) {
              Precondition* p = preconditions[*it];
              result->subsumes.push_back(p);
              result->impact += p->impact;
              // const int kGenerationBit = 2;
              // result->latest_position =
              // OpIndex::FromOffset(std::min(result->latest_position.offset(),
              // p->latest_position.offset()) | kGenerationBit);
              result->latest_position =
                  std::min(result->latest_position, p->latest_position);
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
                       Relation relation, OpIndex latest_position,
                       bool run_minimization = true) {
    Precondition* p = New(relation, latest_position);
    preconditions.push_back(p);
    if (run_minimization) Minimize(preconditions);
  }

  Precondition* New(Relation relation, OpIndex latest_position) {
    Precondition* p = temp_zone_->New<Precondition>(relation, latest_position);
    all_preconditions_.push_back(p);
    return p;
  }

 private:
  const Graph& graph_;
  std::vector<GraphTransformation>& result_;
  Zone* temp_zone_;

  FixedOpIndexSidetable<base::SmallVector<Precondition*, 4>> preconditions_;
  std::vector<Precondition*> all_preconditions_;
};

template <typename Next>
class PreconditionOptimizationReducer
    : public UniformReducerAdapter<PreconditionOptimizationReducer, Next> {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  using Adapter = UniformReducerAdapter<PreconditionOptimizationReducer, Next>;

  void Analyze() {
    std::cout << "\n=== Preconditions ===\n";
    PreconditionAnalysis precondition_analysis(graph_, graph_transformations_,
                                               __ phase_zone());
    precondition_analysis.Run();
    precondition_analysis.PrintState(std::cout);

    std::cout << "\n=== Computed Transformations ===\n";
    for (const GraphTransformation& tf : graph_transformations_) {
      tf.Print(std::cout);
      std::cout << "\n";
    }

    std::cout << "\n=== Postconditions ===\n";
    PostconditionAnalysis postcondition_analysis(graph_, graph_transformations_,
                                                 __ phase_zone());
    postcondition_analysis.Run();
    postcondition_analysis.PrintState(std::cout);

    std::cout << "\n=== Computed Transformations ===\n";
    for (const GraphTransformation& tf : graph_transformations_) {
      tf.Print(std::cout);
      std::cout << "\n";
    }

    Next::Analyze();
  }

  OpIndex EmitOperation(const GraphTransformation& tf,
                        const Operation* old_operation) {
    switch (tf.operation_kind) {
      case GraphTransformation::OperationKind::kDeoptimizeIfNot: {
        DCHECK_NOT_NULL(old_operation);
        const DeoptimizeIfOp& old_deoptimize_if =
            old_operation->Cast<DeoptimizeIfOp>();
        V<FrameState> frame_state =
            __ MapToNewGraph(old_deoptimize_if.frame_state());

        // FIXME: Word32 is very hacky because previously we tracked only
        // int64_t.
        DCHECK(tf.affine_inequality.x.valid());
        V<Word32> lhs = __ MapToNewGraph(tf.affine_inequality.x);
        // TODO: Generalize a.
        DCHECK_EQ(tf.affine_inequality.a, 1);
        if (tf.affine_inequality.b != 0) {
          lhs = __ Word32SignedAddDeoptOnOverflow(
              lhs,
              __ Word32Constant(static_cast<int32_t>(tf.affine_inequality.b)),
              frame_state, FeedbackSource{});
        }

        V<Word32> condition =
            __ Uint32LessThan(lhs, __ MapToNewGraph(tf.affine_inequality.y));
        __ DeoptimizeIfNot(condition, frame_state,
                           old_deoptimize_if.parameters);
        return OpIndex{};
      }
      default:
        UNIMPLEMENTED();
    }
  }

  template <typename Op, typename Continuation>
  OpIndex ReduceInputGraphOperation(OpIndex ig_index, const Op& operation) {
    auto it = std::lower_bound(graph_transformations_.begin(),
                               graph_transformations_.end(), ig_index,
                               [](const GraphTransformation& tf, OpIndex i) {
                                 return tf.at_index < i;
                               });
    if (it != graph_transformations_.end() && it->at_index == ig_index) {
      const GraphTransformation& tf = *it;
      switch (tf.transformation_kind) {
        case GraphTransformation::TransformationKind::kRemove:
          return OpIndex{};
        case GraphTransformation::TransformationKind::kReplace:
          return EmitOperation(tf, &operation);
        default:
          UNIMPLEMENTED();
      }
    }
    return Continuation{this}.ReduceInputGraph(ig_index, operation);
  }

 private:
  const Graph& graph_{__ input_graph()};
  // PreconditionTable preconditions_{__ phase_zone(), &graph_};
  std::vector<GraphTransformation> graph_transformations_;
  // PostconditionTable postconditions_{__ phase_zone(), &graph_};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_PRECONDITION_OPTIMIZATION_REDUCER_H_
