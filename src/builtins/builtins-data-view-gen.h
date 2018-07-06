// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_
#define V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_

#include "src/elements-kind.h"
#include "src/objects/bigint.h"
#include "torque-generated/builtins-base-from-dsl-gen.h"

namespace v8 {
namespace internal {

class DataViewBuiltinsAssembler : public BaseBuiltinsFromDSLAssembler {
 public:
  explicit DataViewBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : BaseBuiltinsFromDSLAssembler(state) {}

  TobiNode<Smi> LoadDataViewByteOffset(TobiNode<JSDataView> data_view) {
    return CAST(LoadObjectField(data_view, JSDataView::kByteOffsetOffset));
  }

  TobiNode<Smi> LoadDataViewByteLength(TobiNode<JSDataView> data_view) {
    return CAST(LoadObjectField(data_view, JSDataView::kByteLengthOffset));
  }

  bool IsTargetLittleEndian() {
#ifdef V8_TARGET_LITTLE_ENDIAN
    return true;
#else
    return false;
#endif
  }

  TobiNode<Int32T> LoadUint8(TobiNode<RawPtrT> data_pointer,
                             TobiNode<IntPtrT> offset) {
    return UncheckedCast<Int32T>(
        Load(MachineType::Uint8(), data_pointer, offset));
  }

  TobiNode<Int32T> LoadInt8(TobiNode<RawPtrT> data_pointer,
                            TobiNode<IntPtrT> offset) {
    return UncheckedCast<Int32T>(
        Load(MachineType::Int8(), data_pointer, offset));
  }

  TobiNode<Int32T> LoadUint16(TobiNode<RawPtrT> data_pointer,
                              TobiNode<IntPtrT> offset) {
    return UncheckedCast<Int32T>(
        Load(MachineType::Uint16(), data_pointer, offset));
  }

  TobiNode<Int32T> LoadInt16(TobiNode<RawPtrT> data_pointer,
                             TobiNode<IntPtrT> offset) {
    return UncheckedCast<Int32T>(
        Load(MachineType::Int16(), data_pointer, offset));
  }

  TobiNode<Uint32T> LoadUint32(TobiNode<RawPtrT> data_pointer,
                               TobiNode<IntPtrT> offset) {
    return UncheckedCast<Uint32T>(
        Load(MachineType::Uint32(), data_pointer, offset));
  }

  TobiNode<Int32T> LoadInt32(TobiNode<RawPtrT> data_pointer,
                             TobiNode<IntPtrT> offset) {
    return UncheckedCast<Int32T>(
        Load(MachineType::Int32(), data_pointer, offset));
  }

  TobiNode<Float32T> LoadFloat32(TobiNode<RawPtrT> data_pointer,
                                 TobiNode<IntPtrT> offset) {
    return UncheckedCast<Float32T>(
        Load(MachineType::Float32(), data_pointer, offset));
  }

  TobiNode<Float64T> LoadFloat64(TobiNode<RawPtrT> data_pointer,
                                 TobiNode<IntPtrT> offset) {
    return UncheckedCast<Float64T>(
        Load(MachineType::Float64(), data_pointer, offset));
  }

  void StoreWord8(TobiNode<RawPtrT> data_pointer, TobiNode<IntPtrT> offset,
                  TobiNode<Word32T> value) {
    StoreNoWriteBarrier(MachineRepresentation::kWord8, data_pointer, offset,
                        value);
  }

  void StoreWord16(TobiNode<RawPtrT> data_pointer, TobiNode<IntPtrT> offset,
                   TobiNode<Word32T> value) {
    StoreNoWriteBarrier(MachineRepresentation::kWord16, data_pointer, offset,
                        value);
  }

  void StoreWord32(TobiNode<RawPtrT> data_pointer, TobiNode<IntPtrT> offset,
                   TobiNode<Word32T> value) {
    StoreNoWriteBarrier(MachineRepresentation::kWord32, data_pointer, offset,
                        value);
  }

  int32_t DataViewElementSize(ElementsKind elements_kind) {
    return ElementsKindToByteSize(elements_kind);
  }

  TobiNode<IntPtrT> DataViewEncodeBigIntBits(bool sign, int32_t digits) {
    return IntPtrConstant(BigInt::SignBits::encode(sign) |
                          BigInt::LengthBits::encode(digits));
  }

  TobiNode<UintPtrT> DataViewDecodeBigIntLength(TobiNode<BigInt> value) {
    TobiNode<WordT> bitfield = LoadBigIntBitfield(value);
    return DecodeWord<BigIntBase::LengthBits>(bitfield);
  }

  TobiNode<UintPtrT> DataViewDecodeBigIntSign(TobiNode<BigInt> value) {
    TobiNode<WordT> bitfield = LoadBigIntBitfield(value);
    return DecodeWord<BigIntBase::SignBits>(bitfield);
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_
