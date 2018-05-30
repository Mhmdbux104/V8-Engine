// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_
#define V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_

#include "src/code-stub-assembler.h"

namespace v8 {
namespace internal {

class DataViewBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit DataViewBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  TNode<Smi> LoadDataViewByteOffset(TNode<JSDataView> data_view) {
    return LoadObjectField<Smi>(data_view, JSDataView::kByteOffsetOffset);
  }

  TNode<Smi> LoadDataViewByteLength(TNode<JSDataView> data_view) {
    return LoadObjectField<Smi>(data_view, JSDataView::kByteLengthOffset);
  }

  TNode<Smi> LoadDataViewInt16(TNode<IntPtrT> data_pointer,
                               TNode<IntPtrT> offset,
                               TNode<BoolT> req_little_endian) {
    TVARIABLE(Int32T, var_result);
    Label copy_bytes(this), overflow(this, &var_result),
        done(this, &var_result);

// Do we need to flip bytes or can we read them as-is?
#ifdef V8_TARGET_LITTLE_ENDIAN
    TNode<BoolT> target_little_endian = BoolConstant(true);
#else
    TNode<BoolT> target_little_endian = BoolConstant(false);
#endif

    GotoIf(Word32Equal(target_little_endian, req_little_endian), &copy_bytes);
    // We have to read and flip bytes manually
    const intptr_t byte_size = 1;

    SloppyTNode<Int32T> b0 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(0 * byte_size)));
    SloppyTNode<Int32T> b1 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(1 * byte_size)));

    // var_result = b0 << 8 + b1;
    var_result =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b0, Int32Constant(8))), b1);
    GotoIf(Int32LessThanOrEqual(Int32Constant(1 << 15), var_result.value()),
           &overflow);
    Goto(&done);

    BIND(&overflow);
    var_result = Signed(Int32Sub(var_result.value(), Int32Constant(1 << 16)));
    Goto(&done);

    BIND(&copy_bytes);
    // We can just use the platform load directly
    SloppyTNode<Int32T> res = Load(MachineType::Int16(), data_pointer, offset);
    var_result = res;
    Goto(&done);

    BIND(&done);
    return SmiFromInt32(var_result.value());
  }

  TNode<Smi> LoadDataViewUint16(TNode<IntPtrT> data_pointer,
                                TNode<IntPtrT> offset,
                                TNode<BoolT> req_little_endian) {
    TVARIABLE(Int32T, var_result);
    Label copy_bytes(this), done(this, &var_result);

// Do we need to flip bytes or can we read them as-is?
#ifdef V8_TARGET_LITTLE_ENDIAN
    TNode<BoolT> target_little_endian = BoolConstant(true);
#else
    TNode<BoolT> target_little_endian = BoolConstant(false);
#endif

    GotoIf(Word32Equal(target_little_endian, req_little_endian), &copy_bytes);
    // We have to read and flip bytes manually
    const intptr_t byte_size = 1;

    SloppyTNode<Int32T> b0 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(0 * byte_size)));
    SloppyTNode<Int32T> b1 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(1 * byte_size)));

    // var_result = b0 << 8 + b1;
    var_result =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b0, Int32Constant(8))), b1);
    Goto(&done);

    BIND(&copy_bytes);
    // We can just use the platform load directly
    SloppyTNode<Int32T> res = Load(MachineType::Uint16(), data_pointer, offset);
    var_result = res;
    Goto(&done);

    BIND(&done);
    return SmiFromInt32(var_result.value());
  }

  TNode<Number> LoadDataViewInt32(TNode<IntPtrT> data_pointer,
                                  TNode<IntPtrT> offset,
                                  TNode<BoolT> req_little_endian) {
    TVARIABLE(Int32T, var_result);
    Label copy_bytes(this), done(this, &var_result);

// Do we need to flip bytes or can we read them as-is?
#ifdef V8_TARGET_LITTLE_ENDIAN
    TNode<BoolT> target_little_endian = BoolConstant(true);
#else
    TNode<BoolT> target_little_endian = BoolConstant(false);
#endif

    GotoIf(Word32Equal(target_little_endian, req_little_endian), &copy_bytes);
    // We have to read and flip bytes manually
    const intptr_t byte_size = 1;

    SloppyTNode<Int32T> b0 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(0 * byte_size)));
    SloppyTNode<Int32T> b1 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(1 * byte_size)));
    SloppyTNode<Int32T> b2 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(2 * byte_size)));
    SloppyTNode<Int32T> b3 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(3 * byte_size)));

    /* var_result = (b0 << 8 + b1) << 16 + (b2 << 8 + b3); *
     *               ~~~~~~~~~~~~           ~~~~~~~~~~~~   *
     *                high part               low part     */
    TNode<Int32T> low_part =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b2, Int32Constant(8))), b3);
    TNode<Int32T> high_part =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b0, Int32Constant(8))), b1);
    var_result =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(high_part, Int32Constant(16))),
                 low_part);
    // We don't need to check ourselves for overflow here
    // since it's taken care of in Int32Add
    Goto(&done);

    BIND(&copy_bytes);
    // We can just use the platform load directly
    SloppyTNode<Int32T> res = Load(MachineType::Int32(), data_pointer, offset);
    var_result = res;
    Goto(&done);

    BIND(&done);
    return ChangeInt32ToTagged(var_result.value());
  }

  TNode<Number> LoadDataViewUint32(TNode<IntPtrT> data_pointer,
                                   TNode<IntPtrT> offset,
                                   TNode<BoolT> req_little_endian) {
    TVARIABLE(Uint32T, var_result);
    Label copy_bytes(this), done(this, &var_result);

// Do we need to flip bytes or can we read them as-is?
#ifdef V8_TARGET_LITTLE_ENDIAN
    TNode<BoolT> target_little_endian = BoolConstant(true);
#else
    TNode<BoolT> target_little_endian = BoolConstant(false);
#endif

    GotoIf(Word32Equal(target_little_endian, req_little_endian), &copy_bytes);
    // We have to read and flip bytes manually
    Print("flip bytes");
    const intptr_t byte_size = 1;

    SloppyTNode<Int32T> b0 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(0 * byte_size)));
    SloppyTNode<Int32T> b1 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(1 * byte_size)));
    SloppyTNode<Int32T> b2 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(2 * byte_size)));
    SloppyTNode<Int32T> b3 =
        Load(MachineType::Uint8(), data_pointer,
             IntPtrAdd(offset, IntPtrConstant(3 * byte_size)));

    /* var_result = (b0 << 8 + b1) << 16 + (b2 << 8 + b3); *
     *               ~~~~~~~~~~~~           ~~~~~~~~~~~~   *
     *                high part               low part     */
    TNode<Int32T> low_part =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b2, Int32Constant(8))), b3);
    TNode<Int32T> high_part =
        Int32Add(UncheckedCast<Int32T>(Word32Shl(b0, Int32Constant(8))), b1);
    var_result = UncheckedCast<Uint32T>(
        Int32Add(UncheckedCast<Int32T>(Word32Shl(high_part, Int32Constant(16))),
                 low_part));
    // The end number always fits in 32 bits by definition, so we don't have to
    // check for overflows
    Goto(&done);

    BIND(&copy_bytes);
    // We can just use the platform load directly
    SloppyTNode<Uint32T> res =
        Load(MachineType::Uint32(), data_pointer, offset);
    var_result = res;
    Goto(&done);

    BIND(&done);
    return ChangeUint32ToTagged(var_result.value());
  }

  TNode<Number> LoadDataViewElement(TNode<IntPtrT> data_pointer,
                                    TNode<Smi> index,
                                    TNode<BoolT> req_little_endian,
                                    ElementsKind elements_kind) {
    TNode<IntPtrT> offset =
        // the offset is a number of bytes, not of elements
        ElementOffsetFromIndex(index, UINT8_ELEMENTS, SMI_PARAMETERS, 0);
    switch (elements_kind) {
      case INT8_ELEMENTS:
        return SmiFromInt32(Load(MachineType::Int8(), data_pointer, offset));
      case UINT8_ELEMENTS:
        return SmiFromInt32(Load(MachineType::Uint8(), data_pointer, offset));
      case INT16_ELEMENTS:
        return LoadDataViewInt16(data_pointer, offset, req_little_endian);
      case UINT16_ELEMENTS:
        return LoadDataViewUint16(data_pointer, offset, req_little_endian);
      case INT32_ELEMENTS:
        return LoadDataViewInt32(data_pointer, offset, req_little_endian);
      case UINT32_ELEMENTS:
        return LoadDataViewUint32(data_pointer, offset, req_little_endian);
      // case FLOAT32_ELEMENTS:
      //   return AllocateHeapNumberWithValue(ChangeFloat32ToFloat64(
      //       Load(MachineType::Float32(), data_pointer, offset)));
      // case FLOAT64_ELEMENTS:
      //   return AllocateHeapNumberWithValue(
      //       Load(MachineType::Float64(), data_pointer, offset));
      // case BIGINT64_ELEMENTS:
      //   return LoadFixedBigInt64ArrayElementAsTagged(data_pointer, offset);
      // case BIGUINT64_ELEMENTS:
      //   return LoadFixedBigUint64ArrayElementAsTagged(data_pointer, offset);
      default:
        UNREACHABLE();
    }
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_DATA_VIEW_GEN_H_
