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

// Untrusted<T> is a wrapper class for primitive values read from inside the
// heap sandbox with the goal of preventing common errors leading to sandbox
// escape issues.
template <typename T>
class Untrusted {
 public:
  explicit Untrusted(T value) : value_(value) {}

  // Doesn't check anything, but can be useful as an annotation, e.g. to
  // make double-fetches stand out.
  T UnsafeValue() const { return value_; }

  T CheckLessThan(T bound) const {
    SBXCHECK_LT(value_, bound);
    return value_;
  }

  T CheckLessEqual(T bound) const {
    SBXCHECK_LE(value_, bound);
    return value_;
  }

  // CHECK-fails when the value isn't in the given [lower, upper) range.
  // T Bounded(T lower, T upper)
  //   requires std::integral<T> || std::floating_point<T>
  // {
  //   SBXCHECK(lower <= value_ && value_ < upper);
  //   return value_;
  // }

  // Tests whether the value is in the given [lower, upper) range, and
  // writes it to {*out} if so.
  std::optional<T> ToRange(T lower, T upper)
    requires std::integral<T> || std::floating_point<T>
  {
    if (value_ >= lower && value_ < upper) {
      return {value_};
    }
    return {};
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

// NOLINTNEXTLINE(whitespace/operators)
#define FOR_EACH_COMPARISON_OP(V) V(==) V(!=) V(<=) V(>=) V(<) V(>)

#define DEFINE_COMPARISON(op)                               \
  friend bool operator op(const Untrusted<T>& lhs, T rhs) { \
    return lhs op Untrusted<T>{rhs};                        \
  }                                                         \
  friend bool operator op(T lhs, const Untrusted<T>& rhs) { \
    return Untrusted<T>{lhs} op rhs;                        \
  }
  FOR_EACH_COMPARISON_OP(DEFINE_COMPARISON)
#undef DEFINE_COMPARISON

#ifndef DEBUG

// Only allow rvalue comparisons in debug mode. This forces users to store the
// untrusted value in a variable to prevent double fetch issues.
#define DELETE_RVALUE_COMPARISON(op)                         \
  friend bool operator op(const Untrusted<T>&&, T) = delete; \
  friend bool operator op(T, const Untrusted<T>&&) = delete;
  FOR_EACH_COMPARISON_OP(DELETE_RVALUE_COMPARISON)
#undef DELETE_RVALUE_COMPARISON

#endif  // DEBUG

#undef FOR_EACH_COMPARISON_OP

#define DEFINE_ARITHMETIC_OP(op)                                            \
  Untrusted<T> operator op(T other) const                                   \
    requires std::is_unsigned_v<T>                                          \
  {                                                                         \
    base::CheckedNumeric<T> result = base::MakeCheckedNum(value_) op other; \
    return Untrusted<T>{result.ValueOrDie()};                               \
  }                                                                         \
  friend Untrusted<T> operator op(T lhs, const Untrusted<T>& rhs) {         \
    return Untrusted<T>{lhs} op rhs.value_;                                 \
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

 private:
  T value_;
};

}  // namespace v8::internal

#endif  // V8_SANDBOX_UNTRUSTED_H_
