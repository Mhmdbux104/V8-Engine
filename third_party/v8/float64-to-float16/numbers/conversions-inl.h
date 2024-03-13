#ifndef THIRD_PARTY_V8_FLOAT64_TO_FLOAT16_NUMBERS_CONVERSIONS_INL_H_
#define THIRD_PARTY_V8_FLOAT64_TO_FLOAT16_NUMBERS_CONVERSIONS_INL_H_

#include "src/numbers/conversions.h"

namespace v8 {
namespace internal {

uint16_t DoubleToFloat16(double value) {
  // Adopted from https://gist.github.com/rygorous/2156668

  constexpr int kFP64ExponentBits = 11;
  constexpr int kFP64MantissaBits = 52;
  constexpr uint64_t kFP64SignMask = 1ULL
                                     << (kFP64ExponentBits + kFP64MantissaBits);
  constexpr uint64_t kFP64Infinity = 2047ULL << kFP64MantissaBits;
  constexpr uint64_t kFP16MaxInFP64 = (1023ULL + 16) << kFP64MantissaBits;

  constexpr int kFP16MantissaBits = 10;
  constexpr uint16_t kFP16qNaN = 0x7e00;
  constexpr uint16_t kFP16Infinity = 0x7c00;

  constexpr int kMantissaBitsToDiscard = kFP64MantissaBits - kFP16MantissaBits;
  constexpr uint64_t kDenormalMagic =
      ((1023ULL - 15) + kMantissaBitsToDiscard + 1) << kFP64MantissaBits;

  uint64_t in = base::bit_cast<uint64_t>(value);
  uint16_t out = 0;

  // Take the absolute value of the input.
  uint64_t sign = in & kFP64SignMask;
  in ^= sign;

  if (in >= kFP16MaxInFP64) {
    // Result is infinity or NaN.
    out = (in > kFP64Infinity) ? kFP16qNaN       // NaN->qNaN
                               : kFP16Infinity;  // Inf->Inf
  } else {
    // Result is a (de)normalized number or zero.

    // e=1009 in binary64 is -14 unbiased, i.e. the smallest binary16 exponent.
    if (in < (1009ULL << kFP64MantissaBits)) {
      // Result is a denormal or zero. Use the magic value and FP addition to
      // align 10 mantissa bits at the bottom of the float. Depends on FP
      // addition being round-to-nearest-even.
      double temp =
          base::bit_cast<double>(in) + base::bit_cast<double>(kDenormalMagic);
      out = base::bit_cast<uint64_t>(temp) - kDenormalMagic;
    } else {
      // Result is not a denormal.

      // Remember if the result mantissa will be odd before rounding.
      uint64_t mant_odd = (in >> kMantissaBitsToDiscard) & 1;

      // Update the exponent and round to nearest even.
      //
      // Rounding to nearest even is handled in two parts. First, adding
      // 0x1ffffffffffULL has the effect that if any of the lower 41 bits of the
      // mantissa are set, the 11th mantissa bit from the front becomes set.
      // Second, adding mant_odd ensures ties are rounded to even.
      in += ((15ULL - 1023) << kFP64MantissaBits) + 0x1ffffffffffULL;
      in += mant_odd;

      out = in >> kMantissaBitsToDiscard;
    }
  }

  out |= sign >> 48;
  return out;
}

}  // namespace internal
}  // namespace v8

#endif  // THIRD_PARTY_V8_FLOAT64_TO_FLOAT16_NUMBERS_CONVERSIONS_INL_H_
