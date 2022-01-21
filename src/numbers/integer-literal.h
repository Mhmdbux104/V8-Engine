// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_NUMBERS_INTEGER_LITERAL_H_
#define V8_NUMBERS_INTEGER_LITERAL_H_

#include "src/base/optional.h"
#include "src/bigint/bigint.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

// template <typename T, bool Safe>
// struct Shifter {
//   static constexpr T shift_right(T value, T shift) { return value >> shift; }
// };
// template <typename T>
// struct Shifter<T, false> {
//   static constexpr T shift_right(T value, T shift) { return T(0); }
// };

class IntegerLiteral {
 public:
  //  using digit_t = bigint::digit_t;
  //  static constexpr int kMaxLength =
  //      (1 << 30) / (kSystemPointerSize * kBitsPerByte);
  IntegerLiteral(bool negative, uint64_t absolute_value)
      : negative_(negative), absolute_value_(absolute_value) {}

  template <typename T>
  explicit IntegerLiteral(T value) : IntegerLiteral(value, true) {}

  //  static IntegerLiteral ForLength(int length, bool sign = false) {
  //    return IntegerLiteral(sign, std::vector<digit_t>(length));
  //  }
  bool is_negative() const { return negative_; }
  void set_negative(bool negative) { negative_ = negative; }
  uint64_t absolute_value() const { return absolute_value_; }
  //  bool sign() const { return sign_; }
  //  void set_sign(bool sign) { sign_ = sign; }
  //  int length() const { return static_cast<int>(digits_.size()); }
  //  bigint::RWDigits GetRWDigits() {
  //    return bigint::RWDigits(digits_.data(),
  //    static_cast<int>(digits_.size()));
  //  }
  //  bigint::Digits GetDigits() const {
  //    return bigint::Digits(const_cast<digit_t*>(digits_.data()),
  //                          static_cast<int>(digits_.size()));
  //  }

  template <typename T>
  bool IsRepresentableAs() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    return Compare(IntegerLiteral(std::numeric_limits<T>::min(), false)) >= 0 &&
           Compare(IntegerLiteral(std::numeric_limits<T>::max(), false)) <= 0;
  }

  template <typename T>
  T To() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    DCHECK(IsRepresentableAs<T>());
    uint64_t v = absolute_value_;
    if (negative_) v = ~v + 1;
    return static_cast<T>(v);
  }

  //  template <typename T>
  //  T To() const {
  //    static_assert(std::is_integral<T>::value, "Integral type required");
  //    base::Optional<T> result_opt = TryTo<T>();
  //    DCHECK(result_opt.has_value());
  //    return *result_opt;
  //  }

  template <typename T>
  base::Optional<T> TryTo() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    if (!IsRepresentableAs<T>()) return base::nullopt;
    return To<T>();
  }

  //  template <typename T>
  //  base::Optional<T> TryTo() const {
  //    static_assert(std::is_integral<T>::value, "Integral type required");
  //    if (!IsRepresentableAs<T>()) return base::nullopt;
  //    using unsigned_t = std::make_unsigned_t<T>;
  //    unsigned_t value = 0;
  //    if (digits_.empty()) return static_cast<T>(value);
  //    for (size_t i = 0; i < digits_.size(); ++i) {
  //      value = value | (static_cast<unsigned_t>(digits_[i])
  //                       << (sizeof(digit_t) * kBitsPerByte * i));
  //    }
  //    if (sign_) {
  //      value = (~value + 1);
  //    }
  //    return static_cast<T>(value);
  //  }

  //  bool IsZero() const {
  //    return std::all_of(digits_.begin(), digits_.end(),
  //                       [](digit_t d) { return d == 0; });
  //  }
  //
  //  void Normalize() {
  //    while (digits_.size() > 0 && digits_[0] == 0) digits_.pop_back();
  //    if (digits_.empty()) sign_ = false;
  //  }

  //  int Compare(const IntegerLiteral& other) const {
  //    int diff = bigint::Compare(GetDigits(), other.GetDigits());
  //    if (diff == 0) {
  //      if (IsZero() || sign() == other.sign()) return 0;
  //      return sign() ? -1 : 1;
  //    } else if (diff < 0) {
  //      return other.sign() ? 1 : -1;
  //    } else {
  //      return sign() ? -1 : 1;
  //    }
  //  }
  int Compare(const IntegerLiteral& other) const {
    if (absolute_value_ == other.absolute_value_) {
      if (absolute_value_ == 0 || is_negative() == other.is_negative())
        return 0;
      return is_negative() ? -1 : 1;
    } else if (absolute_value_ < other.absolute_value_) {
      return other.is_negative() ? 1 : -1;
    } else {
      return is_negative() ? -1 : 1;
    }
  }

  std::string ToString() const;

 private:
  //  IntegerLiteral(bool sign, std::vector<digit_t> digits)
  //      : sign_(sign), digits_(std::move(digits)) {}

  template <typename T>
  explicit IntegerLiteral(T value, bool perform_dcheck) : negative_(false) {
    static_assert(std::is_integral<T>::value, "Integral type required");
    absolute_value_ = static_cast<uint64_t>(value);
    if (value < T(0)) {
      negative_ = true;
      absolute_value_ = ~absolute_value_ + 1;
    }
    if (perform_dcheck) DCHECK_EQ(To<T>(), value);
  }

  //  template <typename T>
  //  explicit IntegerLiteral(T value, bool perform_dcheck) : sign_(false) {
  //    static_assert(std::is_integral<T>::value, "Integral type required");
  //    if (value == T(0)) return;
  //    using unsigned_t = std::make_unsigned_t<T>;
  //    auto absolute = static_cast<unsigned_t>(value);
  //    if (value < T(0)) {
  //      sign_ = true;
  //      absolute = (~absolute) + 1;
  //    }
  //    do {
  //      digits_.push_back(static_cast<digit_t>(absolute));
  //      absolute =
  //          Shifter<unsigned_t, (sizeof(absolute) >
  //                               sizeof(digit_t))>::shift_right(absolute,
  //                                                              sizeof(digit_t)
  //                                                              *
  //                                                                  kBitsPerByte);
  //    } while (absolute != 0);
  //    if (perform_dcheck) DCHECK_EQ(To<T>(), value);
  //  }

  bool negative_;
  //  std::vector<digit_t> digits_;
  uint64_t absolute_value_;
};

inline bool operator==(const IntegerLiteral& x, const IntegerLiteral& y) {
  return x.Compare(y) == 0;
}

inline bool operator!=(const IntegerLiteral& x, const IntegerLiteral& y) {
  return x.Compare(y) != 0;
}

inline std::ostream& operator<<(std::ostream& stream,
                                const IntegerLiteral& literal) {
  return stream << literal.ToString();
}

IntegerLiteral operator<<(const IntegerLiteral& x, const IntegerLiteral& y);
IntegerLiteral operator+(const IntegerLiteral& x, const IntegerLiteral& y);
IntegerLiteral operator|(const IntegerLiteral& x, const IntegerLiteral& y);

}  // namespace internal
}  // namespace v8
#endif  // V8_NUMBERS_INTEGER_LITERAL_H_
