// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_BIGINT_GEN_H_
#define V8_BUILTINS_BUILTINS_BIGINT_GEN_H_

#include "src/codegen/code-stub-assembler.h"
#include "src/objects/bigint.h"

namespace v8 {
namespace internal {

class BigIntBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit BigIntBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  TNode<IntPtrT> ReadBigIntLength(TNode<BigInt> value) {
    TNode<Word32T> bitfield = LoadBigIntBitfield(value);
    return ChangeInt32ToIntPtr(
        Signed(DecodeWord32<BigIntBase::LengthBits>(bitfield)));
  }

  TNode<Uint32T> ReadBigIntSign(TNode<BigInt> value) {
    TNode<Word32T> bitfield = LoadBigIntBitfield(value);
    return DecodeWord32<BigIntBase::SignBits>(bitfield);
  }

  void WriteBigIntSignAndLength(TNode<BigInt> bigint, TNode<Uint32T> sign,
                                TNode<IntPtrT> length) {
    STATIC_ASSERT(BigIntBase::SignBits::kShift == 0);
    TNode<Uint32T> bitfield = Unsigned(
        Word32Or(Word32Shl(TruncateIntPtrToInt32(length),
                           Int32Constant(BigIntBase::LengthBits::kShift)),
                 Word32And(sign, Int32Constant(BigIntBase::SignBits::kMask))));
    StoreBigIntBitfield(bigint, bitfield);
  }

  void CppAbsoluteAddAndCanonicalize(TNode<BigInt> result, TNode<BigInt> x,
                                     TNode<BigInt> y) {
    TNode<ExternalReference> mutable_big_int_absolute_add_and_canonicalize =
        ExternalConstant(
            ExternalReference::
                mutable_big_int_absolute_add_and_canonicalize_function());
    CallCFunction(mutable_big_int_absolute_add_and_canonicalize,
                  MachineType::AnyTagged(),
                  std::make_pair(MachineType::AnyTagged(), result),
                  std::make_pair(MachineType::AnyTagged(), x),
                  std::make_pair(MachineType::AnyTagged(), y));
  }

  void CppAbsoluteSubAndCanonicalize(TNode<BigInt> result, TNode<BigInt> x,
                                     TNode<BigInt> y) {
    TNode<ExternalReference> mutable_big_int_absolute_sub_and_canonicalize =
        ExternalConstant(
            ExternalReference::
                mutable_big_int_absolute_sub_and_canonicalize_function());
    CallCFunction(mutable_big_int_absolute_sub_and_canonicalize,
                  MachineType::AnyTagged(),
                  std::make_pair(MachineType::AnyTagged(), result),
                  std::make_pair(MachineType::AnyTagged(), x),
                  std::make_pair(MachineType::AnyTagged(), y));
  }

  TNode<Int32T> CppAbsoluteCompare(TNode<BigInt> x, TNode<BigInt> y) {
    TNode<ExternalReference> mutable_big_int_absolute_compare =
        ExternalConstant(
            ExternalReference::mutable_big_int_absolute_compare_function());
    TNode<Int32T> result = UncheckedCast<Int32T>(
        CallCFunction(mutable_big_int_absolute_compare, MachineType::Int32(),
                      std::make_pair(MachineType::AnyTagged(), x),
                      std::make_pair(MachineType::AnyTagged(), y)));
    return result;
  }

  TNode<BoolT> IsBigInt64(TNode<BigInt> bigint) {
    DCHECK(Is64());

    Label is_bigint64(this), done(this);
    TVARIABLE(BoolT, result);
    result = BoolConstant(false);

    TNode<IntPtrT> length = ReadBigIntLength(bigint);
    GotoIf(UintPtrGreaterThan(length, UintPtrConstant(1)), &done);
    GotoIf(IntPtrEqual(length, IntPtrConstant(0)), &is_bigint64);

    // The most significant bit of {bigint} must be 0 to fit in int64.
    const uint64_t mask = 1ULL << 63;
    TNode<UintPtrT> lsd = LoadBigIntDigit(bigint, 0);
    GotoIf(Word64Equal(Word64And(TNode<Word64T>::UncheckedCast(lsd),
                                 Int64Constant(mask)),
                       Int64Constant(0)),
           &is_bigint64);
    Goto(&done);

    BIND(&is_bigint64);
    result = BoolConstant(true);
    Goto(&done);

    BIND(&done);
    return result.value();
  }

  TNode<BigInt> TryBigInt64Add(Node* context, TNode<BigInt> lhs,
                               TNode<BigInt> rhs, Label* if_overflow) {
    DCHECK(Is64());

    GotoIfNot(IsBigInt64(lhs), if_overflow);
    GotoIfNot(IsBigInt64(rhs), if_overflow);
    Node* result = CallBuiltin(Builtins::kBigIntAddNoThrow, context, lhs, rhs);
    CSA_ASSERT(this, TaggedIsNotSmi(result));
    TNode<BigInt> sum = CAST(result);

    GotoIfNot(IsBigInt64(sum), if_overflow);
    return sum;
  }
};

}  // namespace internal
}  // namespace v8
#endif  // V8_BUILTINS_BUILTINS_BIGINT_GEN_H_
