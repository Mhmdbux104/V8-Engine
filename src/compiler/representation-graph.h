// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_REPRESENTATION_GRAPH_H_
#define V8_COMPILER_REPRESENTATION_GRAPH_H_

#include "src/base/macros.h"
#include "src/codegen/machine-type.h"
#include "src/compiler/node.h"
#include "src/compiler/operator.h"

namespace v8 {
namespace internal {
namespace compiler {

enum IdentifyZeros { kIdentifyZeros, kDistinguishZeros };

class Truncation final {
 public:
  // Constructors.
  static Truncation None() {
    return Truncation(TruncationKind::kNone, kIdentifyZeros);
  }
  static Truncation Bool() {
    return Truncation(TruncationKind::kBool, kIdentifyZeros);
  }
  static Truncation Word32() {
    return Truncation(TruncationKind::kWord32, kIdentifyZeros);
  }
  static Truncation Word64() {
    return Truncation(TruncationKind::kWord64, kIdentifyZeros);
  }
  static Truncation OddballAndBigIntToNumber(
      IdentifyZeros identify_zeros = kDistinguishZeros) {
    return Truncation(TruncationKind::kOddballAndBigIntToNumber,
                      identify_zeros);
  }
  static Truncation Any(IdentifyZeros identify_zeros = kDistinguishZeros) {
    return Truncation(TruncationKind::kAny, identify_zeros);
  }

  static Truncation Float32() {
    return Truncation(TruncationKind::kFloat32, kDistinguishZeros);
  }

  static Truncation Generalize(Truncation t1, Truncation t2) {
    return Truncation(
        Generalize(t1.kind(), t2.kind()),
        GeneralizeIdentifyZeros(t1.identify_zeros(), t2.identify_zeros()));
  }

  // Queries.
  bool IsUnused() const { return kind_ == TruncationKind::kNone; }
  bool IsUsedAsBool() const {
    return LessGeneral(kind_, TruncationKind::kBool);
  }
  bool IsUsedAsWord32() const {
    return LessGeneral(kind_, TruncationKind::kWord32);
  }
  bool IsUsedAsWord64() const {
    return LessGeneral(kind_, TruncationKind::kWord64);
  }
  bool TruncatesOddballAndBigIntToNumber() const {
    return LessGeneral(kind_, TruncationKind::kOddballAndBigIntToNumber);
  }
  bool IdentifiesUndefinedAndZero() {
    return LessGeneral(kind_, TruncationKind::kWord32) ||
           LessGeneral(kind_, TruncationKind::kBool);
  }
  bool IdentifiesZeroAndMinusZero() const {
    return identify_zeros() == kIdentifyZeros;
  }

  // Operators.
  bool operator==(Truncation other) const {
    return kind() == other.kind() && identify_zeros() == other.identify_zeros();
  }
  bool operator!=(Truncation other) const { return !(*this == other); }

  // Debug utilities.
  const char* description() const;
  bool IsLessGeneralThan(Truncation other) const {
    return LessGeneral(kind(), other.kind()) &&
           LessGeneralIdentifyZeros(identify_zeros(), other.identify_zeros());
  }

  IdentifyZeros identify_zeros() const { return identify_zeros_; }

 private:
  enum class TruncationKind : uint8_t {
    kNone,
    kBool,
    kWord32,
    kWord64,
    kOddballAndBigIntToNumber,
    kFloat32,
    kAny
  };

  explicit Truncation(TruncationKind kind, IdentifyZeros identify_zeros)
      : kind_(kind), identify_zeros_(identify_zeros) {
    DCHECK(kind == TruncationKind::kAny ||
           kind == TruncationKind::kOddballAndBigIntToNumber ||
           kind == TruncationKind::kFloat32 ||
           identify_zeros == kIdentifyZeros);
  }
  TruncationKind kind() const { return kind_; }

  TruncationKind kind_;
  IdentifyZeros identify_zeros_;

  static TruncationKind Generalize(TruncationKind rep1, TruncationKind rep2);
  static IdentifyZeros GeneralizeIdentifyZeros(IdentifyZeros i1,
                                               IdentifyZeros i2);
  static bool LessGeneral(TruncationKind rep1, TruncationKind rep2);
  static bool LessGeneralIdentifyZeros(IdentifyZeros u1, IdentifyZeros u2);
};

class UseInfo;

struct Representation {
  Type type;
  MachineRepresentation representation;
};

inline std::ostream& operator<<(std::ostream& stream,
                                const Representation& rep) {
  return stream << "(" << rep.type << ", " << rep.representation << ")";
}

inline bool operator==(const Representation& lhs, const Representation& rhs) {
  return lhs.type == rhs.type && lhs.representation == rhs.representation;
}

inline std::size_t hash_value(const Representation& r) {
  return hash_value(r.type) ^ hash_value(r.representation);
}

class ConversionOperatorDesc : public ZoneObject {
 public:
  ConversionOperatorDesc(std::string name, const Operator* op,
                         Representation input_representation,
                         Representation output_representation,
                         Truncation truncation, bool requires_effect)
      : name_(std::move(name)),
        op_(op),
        input_representation_(input_representation),
        output_representation_(output_representation),
        truncation_(truncation),
        requires_effect_(requires_effect) {
    DCHECK_IMPLIES(op_ != nullptr, op_->ValueInputCount() == 1);
    DCHECK_IMPLIES(requires_effect_, op_ != nullptr);
    DCHECK_IMPLIES(requires_effect_, op_->EffectInputCount() == 1);
  }

  ConversionOperatorDesc(
      std::string name,
      std::function<const Operator*(const FeedbackSource&)> factory,
      Representation input_representation, Representation output_representation,
      Truncation truncation, bool requires_effect)
      : name_(std::move(name)),
        op_(nullptr),
        factory_(std::move(factory)),
        input_representation_(input_representation),
        output_representation_(output_representation),
        truncation_(truncation),
        requires_effect_(requires_effect) {
    DCHECK(factory_);
  }

  const Representation& input() const { return input_representation_; }
  const Representation& output() const { return output_representation_; }
  bool IsEpsilon() const { return !op_ && !factory_; }
  bool RequiresEffect() const { return requires_effect_; }

  std::string GetName() const {
    if (!name_.empty()) return name_;
    if (op_) return op_->mnemonic();
    if (factory_) return "F";
    return "E";
  }

  int GetCost() const {
    if (op_) return 1;
    if (factory_) return 1;
    return 0;
  }

  const Operator* CreateOperator(const FeedbackSource& feedback) const {
    if (op_) return op_;
    if (factory_) return factory_(feedback);
    return nullptr;
  }

 private:
  std::string name_;
  const Operator* op_;
  std::function<const Operator*(const FeedbackSource&)> factory_;
  Representation input_representation_;
  Representation output_representation_;
  Truncation truncation_;
  bool requires_effect_;
};

class V8_EXPORT_PRIVATE RepresentationGraph final {
  struct Transition {
    std::size_t destination_id;
    Truncation truncation;
    ZoneVector<const ConversionOperatorDesc*> operators;
    Transition(std::size_t destination_id, const Truncation& truncation,
               ZoneVector<const ConversionOperatorDesc*> operators)
        : destination_id(destination_id),
          truncation(truncation),
          operators(std::move(operators)) {}
    bool IsEpsilon() const {
      return operators.size() == 1 && operators[0]->IsEpsilon();
    }
  };
  struct Node {
    std::size_t id;
    Representation representation;
    ZoneVector<Transition> transitions;
    Node(std::size_t id, Representation representation,
         ZoneVector<Transition> transitions)
        : id(id),
          representation(std::move(representation)),
          transitions(std::move(transitions)) {}
  };

 public:
  explicit RepresentationGraph(Zone* zone);

  void RegisterOperator(std::string name, const Operator* op,
                        Representation input_representation,
                        Representation output_representation,
                        Truncation truncation = Truncation::Any(),
                        bool requires_effect = false);
  void RegisterOperator(std::string name, const Operator* op,
                        Representation input_representation,
                        Representation output_representation,
                        bool requires_effect);
  void RegisterOperator(
      std::string name,
      std::function<const Operator*(const FeedbackSource&)> factory,
      Representation input_representation, Representation output_representation,
      Truncation truncation = Truncation::Any(), bool requires_effect = false);
  void RegisterOperator(
      std::string name,
      std::function<const Operator*(const FeedbackSource&)> factory,
      Representation input_representation, Representation output_representation,
      bool requires_effect);
  void AddEpsilonTransition(std::size_t src, std::size_t dst);
  void AddEpsilonTransition(Representation output_representation,
                            Representation use_representation);
  bool FindConversion(Representation output, Representation use,
                      const UseInfo& use_info, bool may_have_effect,
                      ZoneVector<const Operator*>* conversions_out);
  void FindConversionImpl(
      std::size_t current, const Type& output_type, const Type& result_type,
      const Representation& use, const Truncation& truncation,
      bool may_have_effect, ZoneVector<std::size_t>* stack,
      bool allow_next_spontaneous,
      ZoneVector<const ConversionOperatorDesc*>* conversions_out,
      ZoneVector<ZoneVector<const ConversionOperatorDesc*>>* acc);

  void BuildGraph();
  void MinimizeGraph();
  bool PrintGraphToDot(const std::string& filename) const;
  std::size_t GetOrAddNode(const Representation& representation);
  void EnableTrace(bool enabled = true) { trace_this = enabled; }

 private:
  Zone* zone_;
  ZoneVector<ConversionOperatorDesc*> conversions_;
  ZoneVector<Node> nodes_;
  ZoneUnorderedMap<Representation, std::size_t> node_map_;
  bool trace_this;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_REPRESENTATION_GRAPH_H_
