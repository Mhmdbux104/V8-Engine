// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BIGINT_BIGINT_PARSING_H_
#define V8_BIGINT_BIGINT_PARSING_H_

#include <vector>

#include "src/bigint/bigint.h"

namespace v8 {
namespace bigint {

#if defined(__GNUC__) || defined(__clang__)
// Clang supports this since 3.9, GCC since 5.x.
#define HAVE_BUILTIN_MUL_OVERFLOW 1
#else
#define HAVE_BUILTIN_MUL_OVERFLOW 0
#endif

// A container object for all metadata required for parsing a BigInt from
// a string.
// Aggressively optimized not to waste instructions for small cases, while
// also scaling transparently to huge cases.
// Defined here in the header so that {ConsumeChar} can be inlined.
class ProcessorImpl;
class FromStringAccumulator {
 public:
  // {max_digits} is only used for refusing to grow beyond a given size
  // (see "Step 1" below). Does not cause pre-allocation, so feel free to
  // specify a large maximum.
  // TODO(jkummerow): The limit applies to the number of intermediate chunks,
  // whereas the final result will be slightly smaller (depending on {radix}).
  // So setting max_digits=N here will, for sufficiently large N, not actually
  // allow parsing BigInts with N digits. We can fix that if/when anyone cares.
  FromStringAccumulator(int radix, int max_digits)
      : radix_(radix),
#if !HAVE_BUILTIN_MUL_OVERFLOW
        max_multiplier_((~digit_t{0}) / radix),
#endif
        max_digits_(max_digits),
        limit_digit_(radix < 10 ? radix : 10),
        limit_alpha_(radix > 10 ? radix - 10 : 0) {
  }

  ~FromStringAccumulator() {
    delete parts_;
    delete multipliers_;
  }

  // Step 1: Call this method repeatedly to read all characters.
  // This method will return quickly; it does not perform heavy processing.
  enum class Result { kOk, kInvalidChar, kMaxSizeExceeded };
  Result ConsumeChar(uint32_t c) {
    digit_t d;
    if (c - '0' < limit_digit_) {
      d = c - '0';
    } else if ((c | 32u) - 'a' < limit_alpha_) {
      d = (c | 32u) - 'a' + 10;
    } else {
      return Result::kInvalidChar;
    }
#if HAVE_BUILTIN_MUL_OVERFLOW
    digit_t m;
    if (!__builtin_mul_overflow(multiplier_, radix_, &m)) {
      multiplier_ = m;
      part_ = part_ * radix_ + d;
    }
#else
    if (multiplier_ <= max_multiplier_) {
      multiplier_ *= radix_;
      part_ = part_ * radix_ + d;
    }
#endif
    else {  // NOLINT(readability/braces)
      if (!AddPart(multiplier_, part_)) return Result::kMaxSizeExceeded;
      multiplier_ = radix_;
      part_ = d;
    }
    return Result::kOk;
  }

  // Step 2: Call this method to determine the required size for the result.
  int ResultLength() {
    if (!parts_) return part_ > 0 ? 1 : 0;
    if (multiplier_ > 1) {
      multipliers_->push_back(multiplier_);
      parts_->push_back(part_);
      // {ResultLength} should be idempotent.
      multiplier_ = 1;
      part_ = 0;
    }
    return parts_size();
  }

  // Step 3: Use BigIntProcessor::FromString() to retrieve the result into an
  // {RWDigits} struct allocated for the size returned by step 2.

 private:
  friend class ProcessorImpl;
  int parts_size() { return static_cast<int>(parts_->size()); }

  bool AddPart(digit_t multiplier, digit_t part) {
    if (!parts_) {
      parts_ = new std::vector<digit_t>;
      multipliers_ = new std::vector<digit_t>;
    } else if (parts_size() == max_digits_) {
      return false;
    }
    multipliers_->push_back(multiplier);
    parts_->push_back(part);
    return true;
  }

  const digit_t radix_;
#if !HAVE_BUILTIN_MUL_OVERFLOW
  const digit_t max_multiplier_;
#endif
  // The next part to be added to {parts_}, or the only part when sufficient.
  digit_t part_{0};
  digit_t multiplier_{1};
  const int max_digits_;
  const uint32_t limit_digit_;
  const uint32_t limit_alpha_;
  // Avoid allocating these unless we actually need them.
  std::vector<digit_t>* parts_{nullptr};
  std::vector<digit_t>* multipliers_{nullptr};
};

#undef HAVE_BUILTIN_MUL_OVERFLOW

}  // namespace bigint
}  // namespace v8

#endif  // V8_BIGINT_BIGINT_PARSING_H_
