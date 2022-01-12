// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_NUMBERS_INTEGER_LITERAL_H_
#define V8_NUMBERS_INTEGER_LITERAL_H_

#include "src/base/optional.h"
#include "src/bigint/bigint.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

template <typename T, size_t S, bool IsSafe>
struct SafeRightShifter {
  static constexpr T Shift(T value) { return value >> S; }
};
template <typename T, size_t S>
struct SafeRightShifter<T, S, false> {
  static constexpr T Shift(T value) {
    static_assert(std::is_unsigned<T>::value, "Unsigned type expected");
    return T(0);
  }
};

template <size_t S, typename T>
constexpr T SafeRightShift(T value) {
  constexpr bool is_safe = S < (sizeof(T) * kBitsPerByte);
  return SafeRightShifter<T, S, is_safe>::Shift(value);
}

class IntegerLiteral {
 public:
  using digit_t = bigint::digit_t;
  static constexpr int kMaxLength =
      (1 << 30) / (kSystemPointerSize * kBitsPerByte);

  template <typename T>
  explicit IntegerLiteral(T value) : IntegerLiteral(value, true) {}

  static inline IntegerLiteral ForLength(int length, bool sign = false) {
    return IntegerLiteral(sign, std::vector<digit_t>(length));
  }

  inline bool sign() const { return sign_; }
  inline void set_sign(bool sign) { sign_ = sign; }
  inline int length() const { return static_cast<int>(digits_.size()); }
  inline bigint::RWDigits GetRWDigits() {
    return bigint::RWDigits(digits_.data(), static_cast<int>(digits_.size()));
  }
  inline bigint::Digits GetDigits() const {
    return bigint::Digits(const_cast<digit_t*>(digits_.data()),
                          static_cast<int>(digits_.size()));
  }

  inline void Normalize() {
    while (digits_.size() > 0 && digits_[0] == 0) digits_.pop_back();
    if (digits_.empty()) sign_ = false;
  }

  inline std::string ToString() const {
    // Special case 0 here.
    if (IsZero()) return "0";

    int len = bigint::ToStringResultLength(GetDigits(), 10, sign());
    std::vector<char> buffer(len);
    bigint::Processor* processor =
        bigint::Processor::New(new bigint::Platform());
    processor->ToString(buffer.data(), &len, GetDigits(), 10, sign());
    processor->Destroy();
    return std::string(buffer.begin(), buffer.begin() + len);
  }

  template <typename T>
  inline bool IsRepresentableAs() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    return Compare(IntegerLiteral(std::numeric_limits<T>::min(), false)) >= 0 &&
           Compare(IntegerLiteral(std::numeric_limits<T>::max(), false)) <= 0;
  }

  template <typename T>
  inline T To() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    base::Optional<T> result_opt = TryTo<T>();
    DCHECK(result_opt.has_value());
    return *result_opt;
  }

  template <typename T>
  inline base::Optional<T> TryTo() const {
    static_assert(std::is_integral<T>::value, "Integral type required");
    if (!IsRepresentableAs<T>()) return base::nullopt;
    T value = 0;
    if (digits_.empty()) return value;
    for (size_t i = 0; i < digits_.size(); ++i) {
      value = value | (static_cast<T>(digits_[i])
                       << (sizeof(digit_t) * kBitsPerByte * i));
    }
    if (sign_) {
      value = (~value + 1);
    }
    return value;
  }

  inline bool IsZero() const {
    return std::all_of(digits_.begin(), digits_.end(),
                       [](digit_t d) { return d == 0; });
  }

  inline int Compare(const IntegerLiteral& other) const {
    int diff = bigint::Compare(GetDigits(), other.GetDigits());
    if (diff == 0) {
      if (IsZero() || sign() == other.sign()) return 0;
      return sign() ? -1 : 1;
    } else if (diff < 0) {
      return other.sign() ? 1 : -1;
    } else {
      return sign() ? -1 : 1;
    }
  }

 private:
  IntegerLiteral(bool sign, std::vector<digit_t> digits)
      : sign_(sign), digits_(std::move(digits)) {}

  template <typename T>
  explicit IntegerLiteral(T value, bool perform_dcheck) : sign_(false) {
    static_assert(std::is_integral<T>::value, "Integral type required");
    if (value == T(0)) return;
    auto absolute = static_cast<typename std::make_unsigned<T>::type>(value);
    if (value < T(0)) {
      sign_ = true;
      absolute = (~absolute) + 1;
    }
    do {
      digits_.push_back(static_cast<digit_t>(absolute));
      absolute = SafeRightShift<sizeof(digit_t) * kBitsPerByte>(absolute);
    } while (absolute != 0);
    if (perform_dcheck) DCHECK_EQ(To<T>(), value);
  }

  bool sign_;
  std::vector<digit_t> digits_;
};

inline std::ostream& operator<<(std::ostream& stream,
                                const IntegerLiteral& literal) {
  return stream << literal.ToString();
}

inline bool operator==(const IntegerLiteral& lhs, const IntegerLiteral& rhs) {
  return lhs.Compare(rhs) == 0;
}

inline bool operator!=(const IntegerLiteral& lhs, const IntegerLiteral& rhs) {
  return lhs.Compare(rhs) != 0;
}

inline IntegerLiteral operator|(const IntegerLiteral& lhs,
                                const IntegerLiteral& rhs) {
  int result_length = bigint::BitwiseOrResultLength(lhs.length(), rhs.length());
  auto result =
      IntegerLiteral::ForLength(result_length, lhs.sign() || rhs.sign());
  if (lhs.sign()) {
    if (rhs.sign()) {
      bigint::BitwiseOr_NegNeg(result.GetRWDigits(), lhs.GetDigits(),
                               rhs.GetDigits());
    } else {
      bigint::BitwiseOr_PosNeg(result.GetRWDigits(), rhs.GetDigits(),
                               lhs.GetDigits());
    }
  } else {
    if (rhs.sign()) {
      bigint::BitwiseOr_PosNeg(result.GetRWDigits(), lhs.GetDigits(),
                               rhs.GetDigits());
    } else {
      bigint::BitwiseOr_PosPos(result.GetRWDigits(), lhs.GetDigits(),
                               rhs.GetDigits());
    }
  }
  return result;
}

inline IntegerLiteral LeftShiftByAbsolute(const IntegerLiteral& lhs,
                                          IntegerLiteral::digit_t rhs) {
  const int result_length =
      bigint::LeftShift_ResultLength(lhs.length(), lhs.GetDigits().msd(), rhs);
  DCHECK_LE(result_length, IntegerLiteral::kMaxLength);
  auto result = IntegerLiteral::ForLength(result_length, lhs.sign());
  bigint::LeftShift(result.GetRWDigits(), lhs.GetDigits(), rhs);
  return result;
}

inline IntegerLiteral operator<<(const IntegerLiteral& lhs,
                                 const IntegerLiteral& rhs) {
  if (lhs.IsZero() || rhs.IsZero()) return lhs;
  DCHECK_EQ(rhs.length(), 1);
  // We don't support negative left shift here.
  CHECK(!rhs.sign());
  return LeftShiftByAbsolute(lhs, rhs.GetDigits()[0]);
}

inline IntegerLiteral operator+(const IntegerLiteral& lhs,
                                const IntegerLiteral& rhs) {
  const int result_length = bigint::AddSignedResultLength(
      lhs.length(), rhs.length(), lhs.sign() == rhs.sign());
  auto result = IntegerLiteral::ForLength(result_length);
  bool result_sign = bigint::AddSigned(result.GetRWDigits(), lhs.GetDigits(),
                                       lhs.sign(), rhs.GetDigits(), rhs.sign());
  result.set_sign(result_sign);
  result.Normalize();
  return result;
}

}  // namespace internal
}  // namespace v8
#endif  // V8_NUMBERS_INTEGER_LITERAL_H_
