// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/string-builder-buffer-gen.h"

#include "src/builtins/builtins-string-gen.h"

namespace v8 {
namespace internal {

#include "src/codegen/define-code-stub-assembler-macros.inc"

TNode<StringBuilderBuffer> StringBuilderBufferAssembler::New(
    TNode<SBufferT> buffer, TNode<Uint32T> length, TNode<Uint32T> start_index,
    TNode<Uint32T> end_index, Encoding encoding, Structure structure) {
  TNode<HeapObject> result_ho = Allocate(sizeof(StringBuilderBuffer));
  StoreMapNoWriteBarrier(result_ho, MapFor(encoding, structure));

  TNode<StringBuilderBuffer> result = CAST(result_ho);
  StoreObjectFieldNoWriteBarrier(result,
                                 offsetof(StringBuilderBuffer, raw_hash_field_),
                                 Int32Constant(String::kEmptyHashField));
  StoreObjectFieldNoWriteBarrier(result, offsetof(StringBuilderBuffer, length_),
                                 length);
  StoreStartIndex(result, start_index);
  StoreEndIndex(result, end_index);
  StoreBuffer(result, buffer);

  return result;
}

TNode<Map> StringBuilderBufferAssembler::MapFor(Encoding encoding,
                                                Structure structure) {
  return encoding == StringBuilderBuffer::kOneByte
             ? (structure == StringBuilderBuffer::kContiguous
                    ? StringBuilderBufferDirectOneByteMapConstant()
                    : StringBuilderBufferIndirectOneByteMapConstant())
             : (structure == StringBuilderBuffer::kContiguous
                    ? StringBuilderBufferDirectTwoByteMapConstant()
                    : StringBuilderBufferIndirectTwoByteMapConstant());
}

FNode<Uint32T> StringBuilderBufferAssembler::LoadStartIndex(
    TNode<StringBuilderBuffer> builder) {
  return F(state(), LoadObjectField<Uint32T>(
                        builder, offsetof(StringBuilderBuffer, start_index_)));
}

FNode<Uint32T> StringBuilderBufferAssembler::LoadEndIndex(
    TNode<StringBuilderBuffer> builder) {
  return F(state(), LoadObjectField<Uint32T>(
                        builder, offsetof(StringBuilderBuffer, end_index_)));
}

FNode<SBufferT> StringBuilderBufferAssembler::LoadBuffer(
    TNode<StringBuilderBuffer> builder) {
  return F(state(), LoadObjectField<SBufferT>(
                        builder, offsetof(StringBuilderBuffer, buffer_)));
}

void StringBuilderBufferAssembler::StoreStartIndex(
    TNode<StringBuilderBuffer> builder, TNode<Uint32T> v) {
  return StoreObjectFieldNoWriteBarrier<Uint32T>(
      builder, offsetof(StringBuilderBuffer, start_index_), v);
}

void StringBuilderBufferAssembler::StoreEndIndex(
    TNode<StringBuilderBuffer> builder, TNode<Uint32T> v) {
  return StoreObjectFieldNoWriteBarrier<Uint32T>(
      builder, offsetof(StringBuilderBuffer, end_index_), v);
}

void StringBuilderBufferAssembler::StoreBuffer(
    TNode<StringBuilderBuffer> builder, TNode<SBufferT> v) {
  return StoreObjectField(builder, offsetof(StringBuilderBuffer, buffer_), v);
}

TNode<SBufferT> SBufferAssembler::New(TNode<Uint32T> length,
                                      TNode<Uint32T> capacity,
                                      TNode<Uint32T> start_index,
                                      TNode<Uint32T> end_index) {
  CSA_DCHECK(this, WordIsPowerOfTwo(Signed(ChangeUint32ToWord(capacity))));
  CSA_DCHECK(this, Uint32LessThan(start_index, capacity));
  CSA_DCHECK(this, Uint32LessThan(end_index, capacity));
  TNode<Uint32T> byte_array_capacity =
      Uint32Add(capacity, Uint32Constant(SBuffer::kFirstCharIndex));
  auto result = AllocateNonEmptyByteArray(
      Unsigned(ChangeUint32ToWord(byte_array_capacity)));

  {
    // Zero the unused region.
    auto data_start = IntPtrAdd(
        BitcastTaggedToWord(result),
        IntPtrConstant(OFFSET_OF_DATA_START(SBufferT) - kHeapObjectTag));
    auto unused_region_length =
        Unsigned(ChangeUint32ToWord(Uint32Sub(capacity, length)));
    TVARIABLE(RawPtrT, var_unused_region_start, data_start);
    Label call_memset(this), if_clear_suffix(this);
    CSA_DCHECK(this, StringBuilderBufferAssembler{state()}.RegionIsContiguous(
                         start_index, end_index));
    Branch(Word32Equal(start_index, Uint32Constant(0)), &if_clear_suffix,
           &call_memset);

    BIND(&if_clear_suffix);
    var_unused_region_start = ReinterpretCast<RawPtrT>(
        IntPtrAdd(data_start, ChangeUint32ToWord(end_index)));
    Goto(&call_memset);

    BIND(&call_memset);
    // Zero the array.
    // TODO: Consider not calling out to memset.
    auto memset = ExternalConstant(ExternalReference::libc_memset_function());
    static_assert(kSizetSize == kIntptrSize);
    CallCFunction(
        memset, MachineType::Pointer(),
        std::make_pair(MachineType::Pointer(), var_unused_region_start.value()),
        std::make_pair(MachineType::IntPtr(), IntPtrConstant(0)),
        std::make_pair(MachineType::UintPtr(), unused_region_length));
  }

  auto index_mask = Uint32Sub(capacity, Uint32Constant(1));
  StoreStartIndex(result, start_index);
  StoreEndIndex(result, end_index);
  StoreIndexMask(result, index_mask);

  return result;
}

FNode<Uint32T> SBufferAssembler::LoadStartIndex(TNode<SBufferT> buffer) {
  return F(state(),
           LoadObjectField<Uint32T>(buffer, OFFSET_OF_DATA_START(SBufferT) +
                                                SBuffer::kStartIndexIndex));
}

FNode<Uint32T> SBufferAssembler::LoadEndIndex(TNode<SBufferT> buffer) {
  return F(state(),
           LoadObjectField<Uint32T>(buffer, OFFSET_OF_DATA_START(SBufferT) +
                                                SBuffer::kEndIndexIndex));
}

FNode<Uint32T> SBufferAssembler::LoadIndexMask(TNode<SBufferT> buffer) {
  return F(state(),
           LoadObjectField<Uint32T>(buffer, OFFSET_OF_DATA_START(SBufferT) +
                                                SBuffer::kIndexMaskIndex));
}

FNode<Uint32T> SBufferAssembler::LoadCapacity(TNode<SBufferT> buffer) {
  auto byte_array_capacity = Unsigned(
      LoadAndUntagToWord32ObjectField(buffer, FixedArrayBase::kLengthOffset));
  return F(state(), Uint32Sub(byte_array_capacity,
                              Uint32Constant(SBuffer::kFirstCharIndex)));
}

void SBufferAssembler::StoreStartIndex(TNode<SBufferT> buffer,
                                       TNode<Uint32T> v) {
  return StoreObjectFieldNoWriteBarrier<Word32T>(
      buffer, OFFSET_OF_DATA_START(SBufferT) + SBuffer::kStartIndexIndex, v);
}

void SBufferAssembler::StoreEndIndex(TNode<SBufferT> buffer, TNode<Uint32T> v) {
  return StoreObjectFieldNoWriteBarrier<Word32T>(
      buffer, OFFSET_OF_DATA_START(SBufferT) + SBuffer::kEndIndexIndex, v);
}

void SBufferAssembler::StoreIndexMask(TNode<SBufferT> buffer,
                                      TNode<Uint32T> v) {
  return StoreObjectFieldNoWriteBarrier<Word32T>(
      buffer, OFFSET_OF_DATA_START(SBufferT) + SBuffer::kIndexMaskIndex, v);
}

TNode<RawPtrT> SBufferAssembler::PointerToChars(TNode<SBufferT> buffer) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  TNode<IntPtrT> offset =
      IntPtrConstant(OFFSET_OF_DATA_START(SBufferT) + SBuffer::kFirstCharIndex -
                     kHeapObjectTag);
  return RawPtrAdd(ReinterpretCast<RawPtrT>(BitcastTaggedToWord(buffer)),
                   offset);
}

TNode<RawPtrT> SBufferAssembler::PointerToCharsAt(TNode<SBufferT> buffer,
                                                  TNode<Uint32T> i) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  TNode<IntPtrT> offset =
      ElementOffsetFromIndex(Signed(ChangeUint32ToWord(i)), UINT8_ELEMENTS,
                             OFFSET_OF_DATA_START(SBufferT) +
                                 SBuffer::kFirstCharIndex - kHeapObjectTag);
  return RawPtrAdd(ReinterpretCast<RawPtrT>(BitcastTaggedToWord(buffer)),
                   offset);
}

TNode<BoolT> StringBuilderBufferAssembler::RegionIsContiguous(
    TNode<Uint32T> start_index, TNode<Uint32T> end_index) {
  TVARIABLE(BoolT, var_result, Int32TrueConstant());
  Label out(this);

  GotoIf(Uint32LessThan(start_index, end_index), &out);
  GotoIf(Word32Equal(end_index, Uint32Constant(0)), &out);
  var_result = Int32FalseConstant();
  Goto(&out);

  BIND(&out);
  return var_result.value();
}

FNode<Uint32T> StringBuilderBufferAssembler::CopyTo(FNode<SBufferT> dst,
                                                    FNode<Uint32T> dst_index,
                                                    FNode<String> src,
                                                    FNode<Uint32T> length) {
  Label out(this), if_iscontiguous(this), if_isnoncontiguous(this);

  auto s = state();
  auto dst_index_mask = F(s, sbasm()->LoadIndexMask(dst));
  auto new_dst_index = (dst_index + length) & dst_index_mask;
  Branch(RegionIsContiguous(dst_index, new_dst_index), &if_iscontiguous,
         &if_isnoncontiguous);

  BIND(&if_iscontiguous);
  {
    CopyTo(sbasm()->PointerToCharsAt(dst, dst_index), src, Uint32Constant(0),
           length);
    Goto(&out);
  }

  BIND(&if_isnoncontiguous);
  {
    auto cap = F(s, sbasm()->LoadCapacity(dst));
    auto fst_length = cap - dst_index;
    CSA_DCHECK(this, fst_length < length);
    auto snd_length = length - fst_length;
    CopyTo(sbasm()->PointerToCharsAt(dst, dst_index), src, Uint32Constant(0),
           fst_length);
    CopyTo(sbasm()->PointerToChars(dst), src, fst_length, snd_length);
    Goto(&out);
  }

  BIND(&out);
  return new_dst_index;
}

void StringBuilderBufferAssembler::CopyTo(TNode<RawPtrT> dst, TNode<String> src,
                                          TNode<Uint32T> src_index,
                                          TNode<Uint32T> length) {
  Label out(this), if_srcisbuilder(this), if_fail(this);
  GotoIf(IsStringBuilderBufferMap(LoadMap(src)), &if_srcisbuilder);

  // Not a builder.
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  ToDirectStringAssembler tasm{state(), src};
  tasm.ToDirect();
  auto data = Unsigned(tasm.PointerToData(&if_fail));
  auto index_offset = UintPtrAdd(Unsigned(tasm.offset()),
                                 Unsigned(ChangeUint32ToWord(src_index)));
  auto src_data = ReinterpretCast<RawPtrT>(UintPtrAdd(data, index_offset));
  CopyTo(dst, src_data, length);
  Goto(&out);

  BIND(&if_srcisbuilder);
  PrintIfTracing("CopyTo if_srcisbuilder", src);
  auto s = state();
  TNode<StringBuilderBuffer> builder = CAST(src);
  auto src_buffer = LoadBuffer(builder);
  auto index_mask = sbasm()->LoadIndexMask(src_buffer);
  auto start_index = (F(s, src_index) + LoadStartIndex(builder)) & index_mask;
  CopyTo(dst, builder, start_index, length);
  Goto(&out);

  BIND(&if_fail);
  Print(src);
  Print("Unimplemented: runtime bailout");
  CSA_CHECK(this, Int32FalseConstant());
  Unreachable();

  BIND(&out);
}

void StringBuilderBufferAssembler::CopyTo(TNode<RawPtrT> dst,
                                          TNode<StringBuilderBuffer> src,
                                          TNode<Uint32T> src_index,
                                          TNode<Uint32T> length) {
  // TODO: It's currently unclear whether the src_index refers to the abstract
  // string position in `[0, length[`, or a circular buffer index. Currently it
  // refers to the latter, i.e. it's a circular buffer index. This is very
  // error-prone, fix it. Use a dedicated type? Or just naming conventions?
  Label out(this), if_iscontiguous(this), if_isnoncontiguous(this);
  auto s = state();
  auto src_buffer = LoadBuffer(src);
  auto start_index = F(s, src_index);
  auto index_mask = sbasm()->LoadIndexMask(src_buffer);
  auto end_index = (start_index + F(s, length)) & index_mask;
  Branch(RegionIsContiguous(start_index, end_index), &if_iscontiguous,
         &if_isnoncontiguous);

  BIND(&if_iscontiguous);
  PrintIfTracing("CopyTo if_iscontiguous");
  CopyTo(dst, PointerToCharsAt(src, start_index), length);
  Goto(&out);

  BIND(&if_isnoncontiguous);
  PrintIfTracing("CopyTo if_noncontiguous");
  TNode<Uint32T> fst_length =
      Uint32Sub(sbasm()->LoadCapacity(src_buffer), start_index);
  TNode<Uint32T> snd_length = Uint32Sub(length, fst_length);
  CSA_DCHECK(this, Word32NotEqual(fst_length, Uint32Constant(0)));
  CSA_DCHECK(this, Word32NotEqual(snd_length, Uint32Constant(0)));

  CopyTo(dst, sbasm()->PointerToCharsAt(src_buffer, start_index), fst_length);
  dst = ReinterpretCast<RawPtrT>(
      IntPtrAdd(dst, Signed(ChangeUint32ToWord(fst_length))));
  start_index = F(s, Uint32Constant(0));
  CopyTo(dst, sbasm()->PointerToCharsAt(src_buffer, start_index), snd_length);
  Goto(&out);

  BIND(&out);
}

void StringBuilderBufferAssembler::CopyTo(TNode<RawPtrT> dst,
                                          TNode<RawPtrT> src,
                                          TNode<Uint32T> length) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  // TODO: This is just guessing for now:
  static constexpr uint32_t kLowerBoundaryForFastCCall = 64;
  Label copyto_loop(this), out(this);

  GotoIf(Uint32LessThan(length, Uint32Constant(kLowerBoundaryForFastCCall)),
         &copyto_loop);
  CopyTo_FastCCall(dst, src, length);
  Goto(&out);

  BIND(&copyto_loop);
  CopyTo_Loop(dst, src, length);
  Goto(&out);

  BIND(&out);
}

void StringBuilderBufferAssembler::CopyTo_Loop(TNode<RawPtrT> dst,
                                               TNode<RawPtrT> src,
                                               TNode<Uint32T> length) {
  StringBuiltinsAssembler sasm(state());
  sasm.CopyStringCharacters2(src, dst, IntPtrConstant(0), IntPtrConstant(0),
                             Signed(ChangeUint32ToWord(length)),
                             String::ONE_BYTE_ENCODING,
                             String::ONE_BYTE_ENCODING);
}

void StringBuilderBufferAssembler::CopyTo_FastCCall(TNode<RawPtrT> dst,
                                                    TNode<RawPtrT> src,
                                                    TNode<Uint32T> length) {
  auto f = ExternalConstant(ExternalReference::copy_chars_one_one_function());
  auto length_intptr = Signed(ChangeUint32ToWord(length));
  CallCFunction(f, MachineType::Pointer(),
                std::make_pair(MachineType::Pointer(), dst),
                std::make_pair(MachineType::Pointer(), src),
                std::make_pair(MachineType::UintPtr(), length_intptr));
}

TNode<String> StringBuilderBufferAssembler::Flatten(
    TNode<StringBuilderBuffer> builder) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  CSA_DCHECK(this, IsStringBuilderBufferIndirectMap(LoadMap(builder)));

  PrintIfTracing("Flatten", builder);

  auto buffer = LoadBuffer(builder);
  // TODO: Use GrowthStrategy, just in case we are looking at a substring of
  // a large buffer.
  auto capacity = sbasm()->LoadCapacity(buffer);
  auto length = LoadStringLengthAsWord32(builder);
  auto result_start_index = Uint32Constant(0);
  auto result_end_index = Word32And(length, sbasm()->LoadIndexMask(buffer));
  TNode<SBufferT> result_buffer =
      sbasm()->New(length, capacity, result_start_index, result_end_index);

  CopyTo(sbasm()->PointerToChars(result_buffer), builder,
         LoadStartIndex(builder), length);

  auto result = builder;
  StoreMapNoWriteBarrier(result, MapFor(StringBuilderBuffer::kOneByte,
                                        StringBuilderBuffer::kContiguous));
  StoreStartIndex(result, result_start_index);
  StoreEndIndex(result, result_end_index);
  StoreBuffer(result, result_buffer);

  PrintIfTracing("Flatten result", result);

  return result;
}

TNode<Uint32T> SBufferAssembler::GrowthStrategy(
    TNode<Uint32T> current_capacity, TNode<Uint32T> data_byte_length) {
  auto reserved_byte_length =
      Uint32Add(data_byte_length, Unsigned(Word32Shr(data_byte_length, 2)));
  CSA_DCHECK(this,
             WordIsPowerOfTwo(Signed(ChangeUint32ToWord(current_capacity))));
  TVARIABLE(Uint32T, var_result, current_capacity);
  Label loop(this, {&var_result}), out(this);
  Goto(&loop);

  BIND(&loop);
  GotoIf(Uint32GreaterThanOrEqual(var_result.value(), reserved_byte_length),
         &out);
  var_result = Word32Shl(var_result.value(), Uint32Constant(1));
  Goto(&loop);

  BIND(&out);
  return var_result.value();
}

FNode<Uint32T> SBufferAssembler::BufferLength(FNode<SBufferT> buffer,
                                              FNode<Uint32T> start_index,
                                              FNode<Uint32T> end_index,
                                              FNode<Uint32T> capacity) {
  CSA_DCHECK(this, Word32Equal(start_index, LoadStartIndex(buffer)));
  CSA_DCHECK(this, Word32Equal(end_index, LoadEndIndex(buffer)));
  CSA_DCHECK(this, Word32Equal(capacity, LoadCapacity(buffer)));

  TVARIABLE(Uint32T, var_result);
  Label if_isstartbelowend(this), out(this);
  GotoIf(start_index < end_index, &if_isstartbelowend);

  var_result = capacity + end_index - start_index;
  Goto(&out);

  BIND(&if_isstartbelowend);
  var_result = end_index - start_index;
  Goto(&out);

  BIND(&out);
  return F(buffer.state(), var_result.value());
}

FNode<BoolT> SBufferAssembler::IsAppendableAt(
    FNode<SBufferT> buffer, FNode<Uint32T> index, FNode<Uint32T> length,
    FNode<Uint32T> current_start_index, FNode<Uint32T> current_end_index) {
  CSA_DCHECK(this, Word32Equal(current_start_index, LoadStartIndex(buffer)));
  CSA_DCHECK(this, Word32Equal(current_end_index, LoadEndIndex(buffer)));

  TVARIABLE(BoolT, var_result, Int32TrueConstant());
  Label if_false(this), out(this);

  GotoIf(Word32NotEqual(index, current_end_index), &if_false,
         GotoHint::kFallthrough);

  auto current_capacity = F(state(), LoadCapacity(buffer));
  auto current_length = BufferLength(buffer, current_start_index,
                                     current_end_index, current_capacity);
  Branch(current_length + length <= current_capacity, &out, &if_false);

  BIND(&if_false);
  var_result = Int32FalseConstant();
  Goto(&out);

  BIND(&out);
  return F(state(), var_result.value());
}

FNode<Uint32T> SBufferAssembler::Append(FNode<SBufferT> buffer, FNode<String> s,
                                        FNode<Uint32T> s_length,
                                        FNode<Uint32T> current_end_index) {
  CSA_DCHECK(this, IsAppendableAt(buffer, current_end_index, s_length,
                                  F(state(), LoadStartIndex(buffer)),
                                  current_end_index));

  StringBuilderBufferAssembler sasm(state());
  auto new_end_index = sasm.CopyTo(buffer, current_end_index, s, s_length);
  StoreEndIndex(buffer, new_end_index);
  return new_end_index;
}

FNode<BoolT> SBufferAssembler::IsPrependableAt(
    FNode<SBufferT> buffer, FNode<Uint32T> index, FNode<Uint32T> length,
    FNode<Uint32T> current_start_index, FNode<Uint32T> current_end_index) {
  CSA_DCHECK(this, Word32Equal(current_start_index, LoadStartIndex(buffer)));
  CSA_DCHECK(this, Word32Equal(current_end_index, LoadEndIndex(buffer)));

  TVARIABLE(BoolT, var_result, Int32TrueConstant());
  Label if_false(this), out(this);

  GotoIf(Word32NotEqual(index, current_start_index), &if_false,
         GotoHint::kFallthrough);

  auto current_capacity = F(state(), LoadCapacity(buffer));
  auto current_length = BufferLength(buffer, current_start_index,
                                     current_end_index, current_capacity);
  Branch(current_length + length <= current_capacity, &out, &if_false);

  BIND(&if_false);
  var_result = Int32FalseConstant();
  Goto(&out);

  BIND(&out);
  return F(state(), var_result.value());
}

FNode<Uint32T> SBufferAssembler::Prepend(FNode<SBufferT> buffer,
                                         FNode<String> s,
                                         FNode<Uint32T> s_length,
                                         FNode<Uint32T> current_start_index) {
  CSA_DCHECK(this, IsPrependableAt(buffer, current_start_index, s_length,
                                   current_start_index,
                                   F(state(), LoadEndIndex(buffer))));

  StringBuilderBufferAssembler sasm(state());
  auto index_mask = F(state(), LoadIndexMask(buffer));
  auto new_start_index = (current_start_index - s_length) & index_mask;
  sasm.CopyTo(buffer, new_start_index, s, s_length);
  StoreStartIndex(buffer, new_start_index);
  return new_start_index;
}

TNode<StringBuilderBuffer> StringBuilderBufferAssembler::Concat(
    TNode<String> l, TNode<String> r, TNode<Uint32T> length,
    Encoding encoding) {
  DCHECK_NE(encoding, StringBuilderBuffer::kTwoByte);  // TODO.
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  TVARIABLE(String, var_result);
  Label append(this), prepend(this), create(this), out(this);

  CSA_DCHECK(this, Word32NotEqual(Word32And(LoadInstanceType(l),
                                            Int32Constant(kStringEncodingMask)),
                                  Int32Constant(kTwoByteStringTag)));
  CSA_DCHECK(this, Word32NotEqual(Word32And(LoadInstanceType(r),
                                            Int32Constant(kStringEncodingMask)),
                                  Int32Constant(kTwoByteStringTag)));

  GotoIf(IsStringBuilderBufferMap(LoadMap(l)), &append, GotoHint::kLabel);
  Branch(IsStringBuilderBufferMap(LoadMap(r)), &prepend, &create);

  BIND(&append);
  // TODO: In C++, we also handle cases where both l and r are builders.
  var_result = Concat_AppendOrGrow(CAST(l), r, length, encoding);
  Goto(&out);

  BIND(&prepend);
  var_result = Concat_PrependOrGrow(l, CAST(r), length, encoding);
  Goto(&out);

  BIND(&create);
  var_result = Concat_Create(l, r, length, encoding);
  Goto(&out);

  BIND(&out);
  return CAST(var_result.value());
}

TNode<StringBuilderBuffer> StringBuilderBufferAssembler::Concat_AppendOrGrow(
    TNode<StringBuilderBuffer> l, TNode<String> r, TNode<Uint32T> length,
    Encoding encoding) {
  auto s = state();
  auto* sb = sbasm();

  auto b = F(s, LoadBuffer(l));
  auto start_index = F(s, LoadStartIndex(l));
  auto end_index = F(s, LoadEndIndex(l));
  auto l_length = F(s, LoadStringLengthAsWord32(l));
  auto r_length = F(s, LoadStringLengthAsWord32(r));

  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  TVARIABLE(StringBuilderBuffer, var_result);
  Label if_isappendable(this), if_notappendable(this), out(this);
  Branch(sb->IsAppendableAt(b, end_index, r_length, F(s, sb->LoadStartIndex(b)),
                            F(s, sb->LoadEndIndex(b))),
         &if_isappendable, &if_notappendable);

  BIND(&if_notappendable);
  {
    PrintIfTracing("AppendOrGrow notappendable");
    auto new_capacity = sb->GrowthStrategy(sb->LoadCapacity(b), length);
    auto new_start_index = Uint32Constant(0);
    auto new_end_index = length;
    auto new_b =
        F(s, sb->New(length, new_capacity, new_start_index, new_end_index));
    CopyTo(sb->PointerToChars(new_b), l, start_index, l_length);
    CopyTo(sb->PointerToCharsAt(new_b, l_length), r, Uint32Constant(0),
           r_length);
    var_result =
        New(new_b, length, new_start_index, new_end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kContiguous);
    Goto(&out);
  }

  BIND(&if_isappendable);
  {
    PrintIfTracing("AppendOrGrow isappendable");
    auto new_end_index = sbasm()->Append(b, F(s, r), r_length, end_index);
    Label if_iscontiguous(this), if_notcontiguous(this);
    Branch(RegionIsContiguous(start_index, new_end_index), &if_iscontiguous,
           &if_notcontiguous);

    BIND(&if_iscontiguous);
    PrintIfTracing("iscontiguous");
    var_result =
        New(b, length, start_index, new_end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kContiguous);
    Goto(&out);

    BIND(&if_notcontiguous);
    PrintIfTracing("notcontiguous");
    var_result =
        New(b, length, start_index, new_end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kNoncontiguous);
    Goto(&out);
  }

  BIND(&out);
  PrintIfTracing(var_result.value());
  return var_result.value();
}

TNode<StringBuilderBuffer> StringBuilderBufferAssembler::Concat_PrependOrGrow(
    TNode<String> l, TNode<StringBuilderBuffer> r, TNode<Uint32T> length,
    Encoding encoding) {
  auto s = state();
  auto* sb = sbasm();

  auto b = F(s, LoadBuffer(r));
  auto start_index = F(s, LoadStartIndex(r));
  auto end_index = F(s, LoadEndIndex(r));
  auto l_length = F(s, LoadStringLengthAsWord32(l));
  auto r_length = F(s, LoadStringLengthAsWord32(r));

  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  TVARIABLE(StringBuilderBuffer, var_result);
  Label if_isprependable(this), if_notprependable(this), out(this);
  Branch(
      sb->IsPrependableAt(b, start_index, l_length, F(s, sb->LoadStartIndex(b)),
                          F(s, sb->LoadEndIndex(b))),
      &if_isprependable, &if_notprependable);

  BIND(&if_notprependable);
  {
    PrintIfTracing("PrependOrGrow notprependable");
    auto new_capacity = F(s, sb->GrowthStrategy(sb->LoadCapacity(b), length));
    auto new_start_index = new_capacity - F(s, length);
    auto new_end_index = Uint32Constant(0);
    auto new_b =
        F(s, sb->New(length, new_capacity, new_start_index, new_end_index));
    CopyTo(sb->PointerToCharsAt(new_b, new_start_index), l, Uint32Constant(0),
           l_length);
    CopyTo(sb->PointerToCharsAt(new_b, new_start_index + l_length), r,
           start_index, r_length);
    var_result =
        New(new_b, length, new_start_index, new_end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kContiguous);
    Goto(&out);
  }

  BIND(&if_isprependable);
  {
    PrintIfTracing("PrependOrGrow isprependable");
    auto new_start_index = sbasm()->Prepend(b, F(s, l), l_length, start_index);
    Label if_iscontiguous(this), if_notcontiguous(this);
    Branch(RegionIsContiguous(new_start_index, end_index), &if_iscontiguous,
           &if_notcontiguous);

    BIND(&if_iscontiguous);
    var_result =
        New(b, length, new_start_index, end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kContiguous);
    Goto(&out);

    BIND(&if_notcontiguous);
    var_result =
        New(b, length, new_start_index, end_index,
            StringBuilderBuffer::kOneByte, StringBuilderBuffer::kNoncontiguous);
    Goto(&out);
  }

  BIND(&out);
  PrintIfTracing(var_result.value());
  return var_result.value();
}

TNode<StringBuilderBuffer> StringBuilderBufferAssembler::Concat_Create(
    TNode<String> l, TNode<String> r, TNode<Uint32T> length,
    Encoding encoding) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  auto capacity = sbasm()->GrowthStrategy(
      Uint32Constant(SBuffer::kInitialCapacity), length);
  auto start_index = Uint32Constant(0);
  auto b = sbasm()->New(length, capacity, start_index, length);

  Label out(this), if_fail(this);

  ToDirectStringAssembler l_tasm{state(), l};
  l_tasm.ToDirect();
  auto l_data = l_tasm.PointerToData(&if_fail);
  l_data = ReinterpretCast<RawPtrT>(
      UintPtrAdd(Unsigned(l_data), Unsigned(l_tasm.offset())));
  auto l_length = LoadStringLengthAsWord32(l);
  CopyTo(sbasm()->PointerToChars(b), l_data, l_length);
  ToDirectStringAssembler r_tasm{state(), r};
  r_tasm.ToDirect();
  auto r_data = r_tasm.PointerToData(&if_fail);
  r_data = ReinterpretCast<RawPtrT>(
      UintPtrAdd(Unsigned(r_data), Unsigned(r_tasm.offset())));
  CopyTo(sbasm()->PointerToCharsAt(b, l_length), r_data,
         LoadStringLengthAsWord32(r));
  Goto(&out);

  BIND(&if_fail);
  Print(l);
  Print(r);
  Print("Unimplemented: runtime bailout");
  CSA_CHECK(this, Int32FalseConstant());
  Unreachable();

  BIND(&out);
  return New(b, length, start_index, length, encoding,
             StringBuilderBuffer::kContiguous);
}

InternalStringBuilderAssembler::InternalStringBuilderAssembler(
    compiler::CodeAssemblerState* state, FNode<Uint32T> reserved_length)
    : StringBuilderBufferAssembler(state),
      var_end_index_(Uint32Constant(0), this),
      var_length_(Uint32Constant(0), this),
      // Subtle: For WordIsPowerOfTwo.
      var_capacity_(Uint32Constant(1), this),
      var_buffer_(EmptyByteArrayConstant(), this) {
  initial_reserved_length_ = reserved_length;
  // TODO: Make this a variable when adding Prepend.
  start_index_ = F(state, Uint32Constant(0));
}

void InternalStringBuilderAssembler::Append(FNode<String> r,
                                            FNode<Uint32T> r_length) {
  Append(r, F(state(), Uint32Constant(0)), r_length);
}

void InternalStringBuilderAssembler::Append(FNode<String> r,
                                            FNode<Uint32T> r_index,
                                            FNode<Uint32T> r_length) {
  auto s = state();
  auto old_length = F(s, var_length_.value());
  auto new_length = old_length + r_length;
  auto old_capacity = F(s, var_capacity_.value());

  // Grow if needed.
  {
    Label next(this);

    // Subtle: we explicitly ensure one empty buffer slot here so we don't have
    // to deal with index_mask, i.e. with end_index being 0.
    GotoIf(new_length < old_capacity, &next);

    TVARIABLE(Uint32T, var_reservation_length, initial_reserved_length_);
    Label grow(this);
    GotoIf(new_length < initial_reserved_length_, &grow);
    var_reservation_length = new_length;
    Goto(&grow);

    BIND(&grow);
    auto new_capacity =
        sbasm()->GrowthStrategy(old_capacity, var_reservation_length.value());
    auto new_end_index = new_length;
    auto new_b =
        sbasm()->New(new_length, new_capacity, start_index_, old_length);
    CopyTo(sbasm()->PointerToChars(new_b),
           sbasm()->PointerToChars(var_buffer_.value()), old_length);

    var_capacity_ = new_capacity;
    var_buffer_ = new_b;

    Goto(&next);
    BIND(&next);
  }

  // Append.
  CopyTo(sbasm()->PointerToCharsAt(var_buffer_.value(), old_length), r, r_index,
         r_length);

  sbasm()->StoreEndIndex(var_buffer_.value(), new_length);

  var_length_ = new_length;
  var_end_index_ = new_length;
}

TNode<String> InternalStringBuilderAssembler::ToString() {
  TVARIABLE(String, var_result, EmptyStringConstant());
  Label out(this);
  GotoIf(Word32Equal(var_capacity_.value(), Uint32Constant(0)), &out);

  var_result = New(var_buffer_.value(), var_length_.value(), start_index_,
                   var_end_index_.value(), StringBuilderBuffer::kOneByte,
                   StringBuilderBuffer::kContiguous);
  Goto(&out);

  BIND(&out);
  return var_result.value();
}

#include "src/codegen/undef-code-stub-assembler-macros.inc"

}  // namespace internal
}  // namespace v8
