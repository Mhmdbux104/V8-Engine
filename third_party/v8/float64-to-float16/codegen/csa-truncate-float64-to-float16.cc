#include "src/codegen/code-stub-assembler.h"

namespace v8 {
namespace internal {

TNode<Float16T> CodeStubAssembler::TruncateFloat64ToFloat16(
    TNode<Float64T> value) {
  // This is a verbatim CSA implementation of DoubleToFloat16.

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

  TVARIABLE(Uint16T, out);

  TNode<Int64T> signed_in = BitcastFloat64ToInt64(value);

  // Take the absolute value of the input.
  TNode<Word64T> sign = Word64And(signed_in, Uint64Constant(kFP64SignMask));
  TNode<Word64T> in = Word64Xor(signed_in, sign);

  Label if_infinity_or_nan(this), if_finite(this), done(this);
  Branch(Uint64GreaterThanOrEqual(in, Uint64Constant(kFP16MaxInFP64)),
         &if_infinity_or_nan, &if_finite);

  BIND(&if_infinity_or_nan);
  {
    // Result is infinity or NaN.
    out = Select<Uint16T>(
        Uint64GreaterThan(in, Uint64Constant(kFP64Infinity)),
        [=] { return Uint16Constant(kFP16qNaN); },       // NaN->qNaN
        [=] { return Uint16Constant(kFP16Infinity); });  // Inf->Inf
    Goto(&done);
  }

  BIND(&if_finite);
  {
    // Result is a (de)normalized number or zero.

    // e=1009 in binary64 is -14 unbiased, i.e. the smallest binary16 exponent.
    Label if_denormal(this), not_denormal(this);
    Branch(Uint64LessThan(in, Uint64Constant(1009ULL << kFP64MantissaBits)),
           &if_denormal, &not_denormal);

    BIND(&if_denormal);
    {
      // Result is a denormal or zero. Use the magic value and FP addition to
      // align 10 mantissa bits at the bottom of the float. Depends on FP
      // addition being round-to-nearest-even.
      TNode<Float64T> temp =
          Float64Add(BitcastInt64ToFloat64(ReinterpretCast<Int64T>(in)),
                     BitcastInt64ToFloat64(Int64Constant(kDenormalMagic)));
      out = ReinterpretCast<Uint16T>(TruncateWord64ToWord32(
          Uint64Sub(ReinterpretCast<Uint64T>(BitcastFloat64ToInt64(temp)),
                    Uint64Constant(kDenormalMagic))));
      Goto(&done);
    }

    BIND(&not_denormal);
    {
      // Result is not a denormal.

      // Remember if the result mantissa will be odd before rounding.
      TNode<Uint64T> mant_odd = ReinterpretCast<Uint64T>(
          Word64And(Word64Shr(in, Int64Constant(kMantissaBitsToDiscard)),
                    Uint64Constant(1)));

      // Update the exponent and round to nearest even.
      //
      // Rounding to nearest even is handled in two parts. First, adding
      // 0x1ffffffffffULL has the effect that if any of the lower 41 bits of the
      // mantissa are set, the 11th mantissa bit from the front becomes set.
      // Second, adding mant_odd ensures ties are rounded to even.
      TNode<Uint64T> temp1 =
          Uint64Add(ReinterpretCast<Uint64T>(in),
                    Uint64Constant(((15ULL - 1023) << kFP64MantissaBits) +
                                   0x1ffffffffffULL));
      TNode<Uint64T> temp2 = Uint64Add(temp1, mant_odd);

      out = ReinterpretCast<Uint16T>(TruncateWord64ToWord32(
          Word64Shr(temp2, Int64Constant(kMantissaBitsToDiscard))));

      Goto(&done);
    }
  }

  BIND(&done);
  return ReinterpretCast<Float16T>(Word32Or(
      TruncateWord64ToWord32(Word64Shr(sign, Int64Constant(48))), out.value()));
}

}  // namespace internal
}  // namespace v8
