// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPES_H_
#define V8_COMPILER_TURBOSHAFT_TYPES_H_

#include "src/base/bit-field.h"
#include "src/common/globals.h"
#include "src/objects/map.h"
#include "src/objects/turboshaft-types.h"
#include "src/utils/ostreams.h"
#include "src/zone/zone-containers.h"

namespace v8::internal {
class Factory;
}

namespace v8::internal::compiler::turboshaft {

class TypeBase {};

struct TypePayload {
  uint64_t first;
  uint64_t second;

  TypePayload(uint64_t first, uint64_t second) : first(first), second(second) {}
};

enum class CompareResult {
  kTrue,
  kFalse,
  kUnknown,
};

template <int Bits>
struct IntType;
template <>
struct IntType<8> {
  using uint_type = uint8_t;
};
template <>
struct IntType<16> {
  using uint_type = uint16_t;
};
template <>
struct IntType<32> {
  using uint_type = uint32_t;
};
template <>
struct IntType<64> {
  using uint_type = uint64_t;
};
template <int Bits>
using uint_t = typename IntType<Bits>::uint_type;

template <int Bits>
struct ConstWordRangeType {
  using type = uint_t<Bits>;
  explicit ConstWordRangeType(const TypePayload* payload) : payload_(payload) {
    DCHECK_NOT_NULL(payload_);
  }

 protected:
  const TypePayload* p() const { return payload_; }

 public:
  const type& from() const {
    return *reinterpret_cast<const type*>(&payload_->first);
  }
  const type& to() const {
    return *reinterpret_cast<const type*>(&payload_->second);
  }

  bool is_constant() const { return from() == to(); }
  type get_constant() const {
    DCHECK(is_constant());
    return from();
  }

  bool is_complete() const {
    return from() == 0 && to() == std::numeric_limits<type>::max();
  }
  bool is_wrapping() const { return to() < from(); }

  bool Is(const ConstWordRangeType& other) const {
    if (other.is_complete()) return true;
    if (is_wrapping()) {
      if (!other.is_wrapping()) return false;
      return from() >= other.from() && to() <= other.to();
    }
    if (other.is_wrapping()) {
      return from() >= other.from() || to() <= other.to();
    }
    return from() >= other.from() && to() <= other.to();
  }

  CompareResult LessThan(const ConstWordRangeType& other) const {
    if (is_wrapping() || other.is_wrapping()) return CompareResult::kUnknown;
    if (to() < other.from()) return CompareResult::kTrue;
    if (from() >= other.to()) return CompareResult::kFalse;
    return CompareResult::kUnknown;
  }

  CompareResult LessThanOrEqual(const ConstWordRangeType& other) const {
    if (is_wrapping() || other.is_wrapping()) return CompareResult::kUnknown;
    if (to() <= other.from()) return CompareResult::kTrue;
    if (from() > other.to()) return CompareResult::kFalse;
    return CompareResult::kUnknown;
  }

  void PrintTo(std::ostream& stream) const {
    stream << "Word" << Bits;
    if (is_complete()) {  // Nothing to do here.
    } else if (is_constant()) {
      stream << "(" << get_constant() << ")";
    } else {
      stream << "(" << from() << ", " << to() << ")";
    }
  }

 private:
  const TypePayload* payload_;
};

template <int Bits>
struct WordRangeType : public ConstWordRangeType<Bits> {
  using const_base = ConstWordRangeType<Bits>;
  using type = typename const_base::type;

  explicit WordRangeType(TypePayload* payload)
      : ConstWordRangeType<Bits>(payload) {}

  TypePayload* p() const {
    return const_cast<TypePayload*>(this->const_base::p());
  }

 private:
  type& from() { return *reinterpret_cast<type*>(&p()->first); }
  type& to() { return *reinterpret_cast<type*>(&p()->second); }

 public:
  using range_t = WordRangeType<Bits>;
  using const_range_t = const ConstWordRangeType<Bits>;

  void set(const ConstWordRangeType<Bits>& other) {
    from() = other.from();
    to() = other.to();
  }
  void set_constant(type constant) { from() = to() = constant; }
  void set_range(type from, type to) {
    // Normalize complete ranges.
    if (from - 1 == to) {
      from = 0;
      to = std::numeric_limits<type>::max();
    }
    this->from() = from;
    this->to() = to;
  }

  void set_complete() {
    from() = 0;
    to() = std::numeric_limits<type>::max();
  }

  void ShiftRightArithmetic(type shift) {
    DCHECK_GT(shift, 0);
    DCHECK_LT(shift, Bits);
    const type sign_mask = ((type(1) << shift) - 1) << (Bits - shift);
    const bool neg_from = ((type(1) << (Bits - 1)) & from()) != 0;
    const bool neg_to = ((type(1) << (Bits - 1)) & to()) != 0;
    from() >>= shift;
    to() >>= shift;
    // Mimic sign extension.
    if (neg_from) from() |= sign_mask;
    if (neg_to) to() |= sign_mask;
  }

  static void Add(range_t& result, const_range_t& lhs, const_range_t& rhs) {
    if (lhs.is_complete() || rhs.is_complete()) {
      result.set_complete();
    } else {
      // We take elements(lhs) + elements(rhs) < elements(complete_range):
      // (lhs.to() - lhs.from() + 1) + (rhs.to() - rhs.from() + 1)
      // < (std::numeric_limits<type>::max() + 1)
      // is
      // (lhs.to() - lhs.from() + 1) < (std::numeric_limits<type>::max() + 1)
      // - (rhs.to() - rhs.from() + 1)
      // is
      // (lhs.to() - lhs.from() + 1) < std::numeric_limits<type>::max()
      // - rhs.to() + rhs.from()
      if ((lhs.to() - lhs.from() + 1) <
          std::numeric_limits<type>::max() - rhs.to() + rhs.from()) {
        result.set_range(lhs.from() + rhs.from(), lhs.to() + rhs.to());
      } else {
        result.set_complete();
      }
    }
  }

  static void Multiply(range_t& result, const_range_t& lhs,
                       const_range_t& rhs) {
    if (lhs.is_complete() || rhs.is_complete()) {
      result.set_complete();
    } else {
      // TODO(nicohartmann@): Implement this.
      result.set_complete();
    }
  }

  static void BitwiseAnd(range_t& result, const_range_t& lhs,
                         const_range_t& rhs) {
    if (lhs.is_complete()) {
      result.set(rhs);
    } else if (rhs.is_complete()) {
      result.set(lhs);
    } else if (lhs.is_constant() && rhs.is_constant()) {
      result.set_constant(lhs.get_constant() & rhs.get_constant());
    } else {
      // TODO(nicohartmann@): This can be improved further.
      result.set_complete();
    }
  }

  static void BitwiseOr(range_t& result, const_range_t& lhs,
                        const_range_t& rhs) {
    if (lhs.is_complete() || rhs.is_complete()) {
      result.set_complete();
    } else if (lhs.is_constant() && rhs.is_constant()) {
      result.set_constant(lhs.get_constant() | rhs.get_constant());
    } else {
      // TODO(nicohartmann@): This can be improved further.
      result.set_complete();
    }
  }

  static void BitwiseXor(range_t& result, const_range_t& lhs,
                         const_range_t& rhs) {
    if (lhs.is_complete() || rhs.is_complete()) {
      result.set_complete();
    } else if (lhs.is_constant() && rhs.is_constant()) {
      result.set_constant(lhs.get_constant() ^ rhs.get_constant());
    } else {
      // TODO(nicohartmann@): This can be improved further.
      result.set_complete();
    }
  }
};

inline void TruncateWordRangeType64To32(
    const ConstWordRangeType<64>& from_range, WordRangeType<32>& to_range) {
  using result_t = WordRangeType<32>::type;
  to_range.set_range(static_cast<result_t>(from_range.from()),
                     static_cast<result_t>(from_range.to()));
}

inline void BitcastWordRangeType32To64(const ConstWordRangeType<32>& from_range,
                                       WordRangeType<64>& to_range) {
  using result_t = WordRangeType<64>::type;
  to_range.set_range(static_cast<result_t>(from_range.from()),
                     static_cast<result_t>(from_range.to()));
}

inline uint64_t encode_float32(float v) {
  uint64_t buffer = 0;
  memcpy(&buffer, &v, sizeof(float));
  return buffer;
}

inline float decode_float32(uint64_t buffer) {
  float v;
  memcpy(&v, &buffer, sizeof(float));
  return v;
}

inline uint64_t encode_float64(double v) {
  uint64_t buffer;
  memcpy(&buffer, &v, sizeof(double));
  return buffer;
}

inline double decode_float64(uint64_t buffer) {
  double v;
  memcpy(&v, &buffer, sizeof(double));
  return v;
}

class V8_EXPORT_PRIVATE Type {
 public:
  enum class Kind {
    kInvalid,
    kNone,
    kWord32,
    kWord64,
    kFloat32,
    kFloat64,
    kAny,

    kFirstComplexType,
  };

 private:
  using KindField = base::BitField64<Kind, 0, 8>;

  explicit Type(Kind kind, uint64_t payload_first = 0,
                uint64_t payload_second = 0)
      : bitfield_(KindField::encode(kind)),
        payload_(payload_first, payload_second) {}

  Type(Kind kind, TypeBase* base)
      : bitfield_(KindField::encode(kind)),
        payload_(reinterpret_cast<uint64_t>(base), 0) {
    DCHECK_LE(Kind::kFirstComplexType, kind);
  }

 public:
  Type() : Type(Kind::kInvalid) {}

  Kind kind() const { return KindField::decode(bitfield_); }
  const TypePayload* payload() const { return &payload_; }
  TypePayload* mutable_payload() { return &payload_; }
  const TypeBase* base() const {
    DCHECK_LE(Kind::kFirstComplexType, kind());
    return reinterpret_cast<const TypeBase*>(payload_.first);
  }

  static Type Invalid() { return Type(Kind::kInvalid); }
  bool IsInvalid() const { return kind() == Kind::kInvalid; }

  static Type None() { return Type(Kind::kNone); }
  bool IsNone() const { return kind() == Kind::kNone; }

  static Type Word32() {
    Type t(Kind::kWord32);
    WordRangeType<32> range(&t.payload_);
    range.set_complete();
    return t;
  }
  static Type Word32(uint32_t constant) {
    Type t(Kind::kWord32);
    WordRangeType<32> range(&t.payload_);
    range.set_constant(constant);
    return t;
  }
  static Type Word32(uint32_t from, uint32_t to) {
    Type t(Kind::kWord32);
    WordRangeType<32> range(&t.payload_);
    range.set_range(from, to);
    return t;
  }

  static Type Word64() {
    Type t(Kind::kWord64);
    WordRangeType<64> range(&t.payload_);
    range.set_complete();
    return t;
  }
  static Type Word64(uint64_t constant) {
    Type t(Kind::kWord64);
    WordRangeType<64> range(&t.payload_);
    range.set_constant(constant);
    return t;
  }
  static Type Word64(uint64_t from, uint64_t to) {
    Type t(Kind::kWord64);
    WordRangeType<64> range(&t.payload_);
    range.set_range(from, to);
    return t;
  }

  static Type Bit() { return Word32(0, 1); }
  static Type Bit(uint32_t constant) {
    DCHECK(constant == 0 || constant == 1);
    return Word32(constant);
  }

  static Type Float32() {
    return Type(Kind::kFloat32, std::numeric_limits<float>::min(),
                std::numeric_limits<float>::max());
  }
  static Type Float32(float constant) {
    return Type(Kind::kFloat32, encode_float32(constant),
                encode_float32(constant));
  }
  static Type Float32(float min, float max) {
    return Type(Kind::kFloat32, encode_float32(min), encode_float32(max));
  }

  float float32_min() const {
    DCHECK_EQ(kind(), Kind::kFloat32);
    return decode_float32(payload_.first);
  }

  float float32_max() const {
    DCHECK_EQ(kind(), Kind::kFloat32);
    return decode_float32(payload_.second);
  }

  static Type Float64() {
    // TODO(nicohartmann@): Need to handle NaN and stuff...
    return Type(Kind::kFloat64, std::numeric_limits<double>::min(),
                std::numeric_limits<double>::max());
  }
  static Type Float64(double constant) {
    return Type(Kind::kFloat64, encode_float64(constant),
                encode_float64(constant));
  }
  static Type Float64(double min, double max) {
    return Type(Kind::kFloat64, encode_float64(min), encode_float64(max));
  }

  double float64_min() const {
    DCHECK_EQ(kind(), Kind::kFloat64);
    return decode_float64(payload_.first);
  }

  double float64_max() const {
    DCHECK_EQ(kind(), Kind::kFloat64);
    return decode_float64(payload_.second);
  }

  static Type Any() { return Type(Kind::kAny); }

  static Type LeastUpperBound(const Type& l, const Type& r, Zone* zone);

  bool Is(const Type& other) const;
  bool Maybe(const Type& other) const;
  bool Equals(const Type& other) const { return Is(other) && other.Is(*this); }
  void PrintTo(std::ostream& stream) const;
  void Print() const;
  std::string ToString() const {
    std::stringstream stream;
    PrintTo(stream);
    return stream.str();
  }

  Handle<TurboshaftType> AllocateOnHeap(Factory* factory) const;

 private:
  uint64_t bitfield_;
  TypePayload payload_;
};

inline std::ostream& operator<<(std::ostream& stream, const Type& type) {
  type.PrintTo(stream);
  return stream;
}

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_TYPES_H_
