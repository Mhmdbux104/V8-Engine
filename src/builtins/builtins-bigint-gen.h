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

  TNode<BigInt> TryBigInt64Add(Node* context, TNode<BigInt> lhs,
                               TNode<BigInt> rhs, Label* if_overflow) {
    DCHECK(Is64());
    TNode<IntPtrT> lhs_length = ReadBigIntLength(lhs);
    GotoIf(IntPtrGreaterThan(lhs_length, IntPtrConstant(1)), if_overflow);
    TNode<IntPtrT> rhs_length = ReadBigIntLength(rhs);
    GotoIf(IntPtrGreaterThan(rhs_length, IntPtrConstant(1)), if_overflow);

    // If the two most significant bits of {lhs} and {rhs} are 0, the result
    // is definitely in the safe int64 range.
    const uint64_t mask = 3ULL << 62;
    Label lhs_in_range(this), both_in_range(this);
    GotoIf(IntPtrEqual(lhs_length, IntPtrConstant(0)), &lhs_in_range);
    TNode<UintPtrT> lhs_lsd = LoadBigIntDigit(lhs, 0);
    GotoIfNot(Word64Equal(Word64And(TNode<Word64T>::UncheckedCast(lhs_lsd),
                                    Int64Constant(mask)),
                          Int64Constant(0)),
              if_overflow);
    Goto(&lhs_in_range);

    BIND(&lhs_in_range);
    {
      GotoIf(IntPtrEqual(rhs_length, IntPtrConstant(0)), &both_in_range);
      TNode<UintPtrT> rhs_lsd = LoadBigIntDigit(rhs, 0);
      GotoIf(Word64Equal(Word64And(TNode<Word64T>::UncheckedCast(rhs_lsd),
                                   Int64Constant(mask)),
                         Int64Constant(0)),
             &both_in_range);
      Goto(if_overflow);
    }

    BIND(&both_in_range);
    {
      return CAST(CallBuiltin(Builtins::kBigIntAddNoThrow, context, lhs, rhs));
    }
  }
};

}  // namespace internal
}  // namespace v8
#endif  // V8_BUILTINS_BUILTINS_BIGINT_GEN_H_
