// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_UNTRUSTED_H_
#define V8_SANDBOX_UNTRUSTED_H_

#include <concepts>
#include <type_traits>

#include "src/base/numerics/checked_math.h"
#include "src/sandbox/check.h"

namespace v8::internal {

template <typename T>
class Untrusted {
 public:
  explicit Untrusted(T value) : value_(value) {}

  // Doesn't check anything, but can be useful as an annotation, e.g. to
  // make double-fetches stand out.
  T TrustNow() const { return value_; }

  // CHECK-fails when the value isn't in the given [lower, upper) range.
  T Bounded(T lower, T upper)
    requires std::integral<T> || std::floating_point<T>
  {
    SBXCHECK(lower <= value_ && value_ < upper);
    return value_;
  }

  // Tests whether the value is in the given [lower, upper) range, and
  // writes it to {*out} if so.
  bool ToRange(T lower, T upper, T* out)
    requires std::integral<T> || std::floating_point<T>
  {
    if (value_ >= lower && value_ < upper) {
      *out = value_;
      return true;
    }
    return false;
  }

  // For enums that define {kFirst} and {kLast}, and consider every value
  // between and including these two valid.
  T Checked()
    requires(static_cast<std::underlying_type_t<T>>(T::kFirst) <
             static_cast<std::underlying_type_t<T>>(T::kLast))
  {
#ifdef V8_ENABLE_SANDBOX
    using UT = std::underlying_type_t<T>;
    SBXCHECK(static_cast<UT>(value_) >= static_cast<UT>(T::kFirst) &&
             static_cast<UT>(value_) <= static_cast<UT>(T::kLast));
#endif
    return value_;
  }

  // For bool-valued enums.
  T Checked()
    requires std::is_same_v<bool, std::underlying_type_t<T>>
  {
    SBXCHECK_EQ((static_cast<uint32_t>(value_) & 1),
                static_cast<uint32_t>(value_));
    return value_;
  }

  // For sparsely-valued enums, we require a standalone {bool is_valid(T)}
  // checker.
  T Checked()
    requires requires(T t) { std::is_same_v<bool, decltype(is_valid(t))>; }
  {
    SBXCHECK(is_valid(value_));
    return value_;
  }

  // For class/struct types T, a {bool T::is_valid()} method is also fine.
  T Checked()
    requires requires(T t) { std::is_same_v<bool, decltype(t.is_valid())>; }
  {
    SBXCHECK(value_.is_valid());
    return value_;
  }

  friend bool operator==(const Untrusted<T>&, const Untrusted<T>&) = default;
  friend auto operator<=>(const Untrusted<T>&, const Untrusted<T>&) = default;

#ifdef DEBUG

#define DEFINE_COMPARISONS(op)                              \
  friend bool operator op(const Untrusted<T>& lhs, T rhs) { \
    return lhs op Untrusted<T>{rhs};                        \
  }                                                         \
  friend bool operator op(T lhs, const Untrusted<T>& rhs) { \
    return Untrusted<T>{lhs} op rhs;                        \
  }
  DEFINE_COMPARISONS(==)
  DEFINE_COMPARISONS(!=)
  DEFINE_COMPARISONS(<=)
  DEFINE_COMPARISONS(>=)
  DEFINE_COMPARISONS(<)  // NOLINT(whitespace/operators)
  DEFINE_COMPARISONS(>)  // NOLINT(whitespace/operators)

#undef DEFINE_T_COMPARISON

#endif  // DEBUG

#define DEFINE_ARITHMETIC_OP(op)                                            \
  Untrusted<T> operator op(T other) const                                   \
    requires std::is_unsigned_v<T>                                          \
  {                                                                         \
    base::CheckedNumeric<T> result = base::MakeCheckedNum(value_) op other; \
    return Untrusted<T>{result.ValueOrDie()};                               \
  }                                                                         \
  Untrusted<T> operator op(const Untrusted<T>& other) const {               \
    return *this op other.value_;                                           \
  }                                                                         \
  void operator op##=(T other) { value_ = (*this op other).value_; }        \
  void operator op##=(const Untrusted<T>& other) {                          \
    value_ = (*this op other).value_;                                       \
  }

  DEFINE_ARITHMETIC_OP(+)
  DEFINE_ARITHMETIC_OP(-)
  DEFINE_ARITHMETIC_OP(*)
  DEFINE_ARITHMETIC_OP(<<)

#undef DEFINE_ARITHMETIC_OP

  // Untrusted<T> operator-(T other) const
  //   requires std::is_unsigned_v<T>
  // {
  //   base::CheckedNumeric<T> result = base::MakeCheckedNum(value_) - other;
  //   return Untrusted<T>{result.ValueOrDie()};
  // }

  // Untrusted<T> operator+(T other) const
  //   requires std::is_unsigned_v<T>
  // {
  //   base::CheckedNumeric<T> result = base::MakeCheckedNum(value_) + other;
  //   return Untrusted<T>{result.ValueOrDie()};
  // }

  // Untrusted<T> operator+(Untrusted<T> other) const
  //   requires std::is_unsigned_v<T>
  // {
  //   return *this + other.value_;
  // }

  // void operator+=(T other)
  //   requires std::is_unsigned_v<T>
  // {
  //   SBXCHECK_LE(other, std::numeric_limits<T>::max() - value_);
  //   value_ += other;
  // }

  // void operator+=(const Untrusted<T>& other)
  //   requires std::is_unsigned_v<T>
  // {
  //   *this += other.value_;
  // }

  // Untrusted<T> operator*(T other)
  //   requires std::is_unsigned_v<T>
  // {
  //   Untrusted<T> result = Untrusted<T>{value_};
  //   result *= other;
  //   return result;
  // }

  // void operator*=(T other)
  //   requires std::is_unsigned_v<T>
  // {
  //   value_ = (base::MakeCheckedNum(value_) * other).ValueOrDie();
  // }

  // Untrusted<T> operator<<(T shift)
  //   requires std::is_unsigned_v<T>
  // {
  //   return Untrusted<T>{(base::MakeCheckedNum(value_) <<
  //   shift).ValueOrDie()};
  // }

 private:
  T value_;
};

}  // namespace v8::internal

#endif  // V8_SANDBOX_UNTRUSTED_H_
