// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory-base.h"

#include "src/ast/ast.h"
#include "src/handles/handles-inl.h"
#include "src/heap/factory.h"
#include "src/heap/off-thread-factory.h"
#include "src/objects/shared-function-info-inl.h"

namespace v8 {
namespace internal {

template <typename Impl>
FactoryHandle<Impl, FixedArray> FactoryBase<Impl>::NewFixedArrayWithMap(
    Map map, int length, AllocationType allocation) {
  // Zero-length case must be handled outside, where the knowledge about
  // the map is.
  DCHECK_LT(0, length);
  return NewFixedArrayWithFiller(
      map, length, read_only_roots().undefined_value(), allocation);
}

template <typename Impl>
FactoryHandle<Impl, FixedArray> FactoryBase<Impl>::NewFixedArrayWithFiller(
    Map map, int length, Object filler, AllocationType allocation) {
  HeapObject result = AllocateRawFixedArray(length, allocation);
  result.set_map_after_allocation(map, SKIP_WRITE_BARRIER);
  FactoryHandle<Impl, FixedArray> array =
      impl()->MakeHandle(FixedArray::cast(result));
  array->set_length(length);
  MemsetTagged(array->data_start(), filler, length);
  return array;
}

template <typename Impl>
FactoryHandle<Impl, SharedFunctionInfo>
FactoryBase<Impl>::NewSharedFunctionInfoForLiteral(
    FunctionLiteral* literal, FactoryHandle<Impl, Script> script,
    bool is_toplevel) {
  FunctionKind kind = literal->kind();
  FactoryHandle<Impl, SharedFunctionInfo> shared = NewSharedFunctionInfo(
      impl()->MakeMaybeHandle(literal->name()),
      FactoryMaybeHandle<Impl, Code>(), Builtins::kCompileLazy, kind);
  SharedFunctionInfo::InitFromFunctionLiteral(impl(), shared, literal,
                                              is_toplevel);
  shared->SetScript(read_only_roots(), *script, literal->function_literal_id(),
                    false);
  return shared;
}

template <typename Impl>
FactoryHandle<Impl, PreparseData> FactoryBase<Impl>::NewPreparseData(
    int data_length, int children_length) {
  int size = PreparseData::SizeFor(data_length, children_length);
  FactoryHandle<Impl, PreparseData> result =
      impl()->MakeHandle(PreparseData::cast(AllocateRawWithImmortalMap(
          size, AllocationType::kOld, read_only_roots().preparse_data_map())));
  result->set_data_length(data_length);
  result->set_children_length(children_length);
  MemsetTagged(result->inner_data_start(), read_only_roots().null_value(),
               children_length);
  result->clear_padding();
  return result;
}

template <typename Impl>
FactoryHandle<Impl, UncompiledDataWithoutPreparseData>
FactoryBase<Impl>::NewUncompiledDataWithoutPreparseData(
    FactoryHandle<Impl, String> inferred_name, int32_t start_position,
    int32_t end_position) {
  FactoryHandle<Impl, UncompiledDataWithoutPreparseData> result =
      impl()->MakeHandle(UncompiledDataWithoutPreparseData::cast(
          NewWithImmortalMap(impl()
                                 ->read_only_roots()
                                 .uncompiled_data_without_preparse_data_map(),
                             AllocationType::kOld)));

  result->Init(impl(), *inferred_name, start_position, end_position);
  return result;
}

template <typename Impl>
FactoryHandle<Impl, UncompiledDataWithPreparseData>
FactoryBase<Impl>::NewUncompiledDataWithPreparseData(
    FactoryHandle<Impl, String> inferred_name, int32_t start_position,
    int32_t end_position, FactoryHandle<Impl, PreparseData> preparse_data) {
  FactoryHandle<Impl, UncompiledDataWithPreparseData> result =
      impl()->MakeHandle(UncompiledDataWithPreparseData::cast(
          NewWithImmortalMap(impl()
                                 ->read_only_roots()
                                 .uncompiled_data_with_preparse_data_map(),
                             AllocationType::kOld)));

  result->Init(impl(), *inferred_name, start_position, end_position,
               *preparse_data);

  return result;
}

template <typename Impl>
FactoryHandle<Impl, SharedFunctionInfo>
FactoryBase<Impl>::NewSharedFunctionInfo(
    FactoryMaybeHandle<Impl, String> maybe_name,
    FactoryMaybeHandle<Impl, HeapObject> maybe_function_data,
    int maybe_builtin_index, FunctionKind kind) {
  FactoryHandle<Impl, SharedFunctionInfo> shared = NewSharedFunctionInfo();

  // Function names are assumed to be flat elsewhere.
  FactoryHandle<Impl, String> shared_name;
  bool has_shared_name = maybe_name.ToHandle(&shared_name);
  if (has_shared_name) {
    FactoryHandle<Impl, String> flat_name =
        String::Flatten(impl(), shared_name);
    shared->set_name_or_scope_info(*flat_name);
  } else {
    DCHECK_EQ(shared->name_or_scope_info(),
              SharedFunctionInfo::kNoSharedNameSentinel);
  }

  FactoryHandle<Impl, HeapObject> function_data;
  if (maybe_function_data.ToHandle(&function_data)) {
    // If we pass function_data then we shouldn't pass a builtin index, and
    // the function_data should not be code with a builtin.
    DCHECK(!Builtins::IsBuiltinId(maybe_builtin_index));
    DCHECK_IMPLIES(function_data->IsCode(),
                   !Code::cast(*function_data).is_builtin());
    shared->set_function_data(*function_data);
  } else if (Builtins::IsBuiltinId(maybe_builtin_index)) {
    shared->set_builtin_id(maybe_builtin_index);
  } else {
    shared->set_builtin_id(Builtins::kIllegal);
  }

  shared->CalculateConstructAsBuiltin();
  shared->set_kind(kind);

  // #ifdef VERIFY_HEAP
  //   shared->SharedFunctionInfoVerify(isolate());
  // #endif  // VERIFY_HEAP
  return shared;
}

template <typename Impl>
FactoryHandle<Impl, SeqOneByteString>
FactoryBase<Impl>::NewOneByteInternalizedString(
    const Vector<const uint8_t>& str, uint32_t hash_field) {
  FactoryHandle<Impl, SeqOneByteString> result =
      AllocateRawOneByteInternalizedString(str.length(), hash_field);
  DisallowHeapAllocation no_gc;
  MemCopy(result->GetChars(no_gc), str.begin(), str.length());
  return result;
}

template <typename Impl>
FactoryHandle<Impl, SeqTwoByteString>
FactoryBase<Impl>::NewTwoByteInternalizedString(const Vector<const uc16>& str,
                                                uint32_t hash_field) {
  FactoryHandle<Impl, SeqTwoByteString> result =
      AllocateRawTwoByteInternalizedString(str.length(), hash_field);
  DisallowHeapAllocation no_gc;
  MemCopy(result->GetChars(no_gc), str.begin(), str.length() * kUC16Size);
  return result;
}

template <typename Impl>
FactoryMaybeHandle<Impl, SeqOneByteString>
FactoryBase<Impl>::NewRawOneByteString(int length, AllocationType allocation) {
  if (length > String::kMaxLength || length < 0) {
    return impl()->template Throw<SeqOneByteString>(
        impl()->NewInvalidStringLengthError());
  }
  DCHECK_GT(length, 0);  // Use Factory::empty_string() instead.
  int size = SeqOneByteString::SizeFor(length);
  DCHECK_GE(SeqOneByteString::kMaxSize, size);

  HeapObject result = AllocateRawWithImmortalMap(
      size, allocation, read_only_roots().one_byte_string_map());
  FactoryHandle<Impl, SeqOneByteString> string =
      impl()->MakeHandle(SeqOneByteString::cast(result));
  string->set_length(length);
  string->set_hash_field(String::kEmptyHashField);
  DCHECK_EQ(size, string->Size());
  return string;
}

template <typename Impl>
FactoryMaybeHandle<Impl, SeqTwoByteString>
FactoryBase<Impl>::NewRawTwoByteString(int length, AllocationType allocation) {
  if (length > String::kMaxLength || length < 0) {
    return impl()->template Throw<SeqTwoByteString>(
        impl()->NewInvalidStringLengthError());
  }
  DCHECK_GT(length, 0);  // Use Factory::empty_string() instead.
  int size = SeqTwoByteString::SizeFor(length);
  DCHECK_GE(SeqTwoByteString::kMaxSize, size);

  HeapObject result = AllocateRawWithImmortalMap(
      size, allocation, read_only_roots().string_map());
  FactoryHandle<Impl, SeqTwoByteString> string =
      impl()->MakeHandle(SeqTwoByteString::cast(result));
  string->set_length(length);
  string->set_hash_field(String::kEmptyHashField);
  DCHECK_EQ(size, string->Size());
  return string;
}

template <typename Impl>
FactoryMaybeHandle<Impl, String> FactoryBase<Impl>::NewConsString(
    FactoryHandle<Impl, String> left, FactoryHandle<Impl, String> right) {
  if (left->IsThinString()) {
    left = impl()->MakeHandle(ThinString::cast(*left).actual());
  }
  if (right->IsThinString()) {
    right = impl()->MakeHandle(ThinString::cast(*right).actual());
  }
  int left_length = left->length();
  if (left_length == 0) return right;
  int right_length = right->length();
  if (right_length == 0) return left;

  int length = left_length + right_length;

  if (length == 2) {
    uint16_t c1 = left->Get(0);
    uint16_t c2 = right->Get(0);
    return impl()->MakeOrFindTwoCharacterString(c1, c2);
  }

  // Make sure that an out of memory exception is thrown if the length
  // of the new cons string is too large.
  if (length > String::kMaxLength || length < 0) {
    return impl()->template Throw<String>(
        impl()->NewInvalidStringLengthError());
  }

  bool left_is_one_byte = left->IsOneByteRepresentation();
  bool right_is_one_byte = right->IsOneByteRepresentation();
  bool is_one_byte = left_is_one_byte && right_is_one_byte;

  // If the resulting string is small make a flat string.
  if (length < ConsString::kMinLength) {
    // Note that neither of the two inputs can be a slice because:
    STATIC_ASSERT(ConsString::kMinLength <= SlicedString::kMinLength);
    DCHECK(left->IsFlat());
    DCHECK(right->IsFlat());

    STATIC_ASSERT(ConsString::kMinLength <= String::kMaxLength);
    if (is_one_byte) {
      FactoryHandle<Impl, SeqOneByteString> result =
          NewRawOneByteString(length).ToHandleChecked();
      DisallowHeapAllocation no_gc;
      uint8_t* dest = result->GetChars(no_gc);
      // Copy left part.
      const uint8_t* src = left->IsExternalString()
                               ? ExternalOneByteString::cast(*left).GetChars()
                               : SeqOneByteString::cast(*left).GetChars(no_gc);
      for (int i = 0; i < left_length; i++) *dest++ = src[i];
      // Copy right part.
      src = right->IsExternalString()
                ? ExternalOneByteString::cast(*right).GetChars()
                : SeqOneByteString::cast(*right).GetChars(no_gc);
      for (int i = 0; i < right_length; i++) *dest++ = src[i];
      return result;
    }

    FactoryHandle<Impl, SeqTwoByteString> result =
        NewRawTwoByteString(length).ToHandleChecked();

    DisallowHeapAllocation pointer_stays_valid;
    uc16* sink = result->GetChars(pointer_stays_valid);
    String::WriteToFlat(*left, sink, 0, left->length());
    String::WriteToFlat(*right, sink + left->length(), 0, right->length());
    return result;
  }

  return NewConsString(left, right, length, is_one_byte);
}

template <typename Impl>
FactoryHandle<Impl, String> FactoryBase<Impl>::NewConsString(
    FactoryHandle<Impl, String> left, FactoryHandle<Impl, String> right,
    int length, bool one_byte) {
  DCHECK(!left->IsThinString());
  DCHECK(!right->IsThinString());
  DCHECK_GE(length, ConsString::kMinLength);
  DCHECK_LE(length, String::kMaxLength);

  FactoryHandle<Impl, ConsString> result = impl()->MakeHandle(ConsString::cast(
      one_byte
          ? NewWithImmortalMap(read_only_roots().cons_one_byte_string_map(),
                               AllocationType::kYoung)
          : NewWithImmortalMap(read_only_roots().cons_string_map(),
                               AllocationType::kYoung)));

  DisallowHeapAllocation no_gc;
  WriteBarrierMode mode = result->GetWriteBarrierMode(no_gc);

  result->set_hash_field(String::kEmptyHashField);
  result->set_length(length);
  result->set_first(*left, mode);
  result->set_second(*right, mode);
  return result;
}

template <typename Impl>
FactoryHandle<Impl, ScopeInfo> FactoryBase<Impl>::NewScopeInfo(
    int length, AllocationType type) {
  DCHECK(type == AllocationType::kOld || type == AllocationType::kReadOnly);
  return FactoryHandle<Impl, ScopeInfo>::cast(
      NewFixedArrayWithMap(read_only_roots().scope_info_map(), length, type));
}

template <typename Impl>
FactoryHandle<Impl, SharedFunctionInfo>
FactoryBase<Impl>::NewSharedFunctionInfo() {
  Map map = read_only_roots().shared_function_info_map();

  FactoryHandle<Impl, SharedFunctionInfo> shared = impl()->MakeHandle(
      SharedFunctionInfo::cast(NewWithImmortalMap(map, AllocationType::kOld)));
  int unique_id = -1;
#if V8_SFI_HAS_UNIQUE_ID
  unique_id = impl()->GetNextUniqueSharedFunctionInfoId();
#endif  // V8_SFI_HAS_UNIQUE_ID

  shared->Init(read_only_roots(), unique_id);

  // #ifdef VERIFY_HEAP
  //   shared->SharedFunctionInfoVerify(isolate());
  // #endif  // VERIFY_HEAP
  return shared;
}

template <typename Impl>
FactoryHandle<Impl, SeqOneByteString>
FactoryBase<Impl>::AllocateRawOneByteInternalizedString(int length,
                                                        uint32_t hash_field) {
  CHECK_GE(String::kMaxLength, length);
  // The canonical empty_string is the only zero-length string we allow.
  // DCHECK_IMPLIES(
  //     length == 0,
  //     isolate()->roots_table()[RootIndex::kempty_string] == kNullAddress);

  Map map = read_only_roots().one_byte_internalized_string_map();
  int size = SeqOneByteString::SizeFor(length);
  HeapObject result = AllocateRawWithImmortalMap(
      size,
      impl()->CanAllocateInReadOnlySpace() ? AllocationType::kReadOnly
                                           : AllocationType::kOld,
      map);
  FactoryHandle<Impl, SeqOneByteString> answer =
      impl()->MakeHandle(SeqOneByteString::cast(result));
  answer->set_length(length);
  answer->set_hash_field(hash_field);
  DCHECK_EQ(size, answer->Size());
  return answer;
}

template <typename Impl>
FactoryHandle<Impl, SeqTwoByteString>
FactoryBase<Impl>::AllocateRawTwoByteInternalizedString(int length,
                                                        uint32_t hash_field) {
  CHECK_GE(String::kMaxLength, length);
  DCHECK_NE(0, length);  // Use Heap::empty_string() instead.

  Map map = read_only_roots().internalized_string_map();
  int size = SeqTwoByteString::SizeFor(length);
  HeapObject result =
      AllocateRawWithImmortalMap(size, AllocationType::kOld, map);
  FactoryHandle<Impl, SeqTwoByteString> answer =
      impl()->MakeHandle(SeqTwoByteString::cast(result));
  answer->set_length(length);
  answer->set_hash_field(hash_field);
  DCHECK_EQ(size, result.Size());
  return answer;
}

template <typename Impl>
HeapObject FactoryBase<Impl>::AllocateRawArray(int size,
                                               AllocationType allocation) {
  HeapObject result = AllocateRaw(size, allocation);
  if (size > kMaxRegularHeapObjectSize && FLAG_use_marking_progress_bar) {
    MemoryChunk* chunk = MemoryChunk::FromHeapObject(result);
    chunk->SetFlag<AccessMode::ATOMIC>(MemoryChunk::HAS_PROGRESS_BAR);
  }
  return result;
}

template <typename Impl>
HeapObject FactoryBase<Impl>::AllocateRawFixedArray(int length,
                                                    AllocationType allocation) {
  if (length < 0 || length > FixedArray::kMaxLength) {
    impl()->FatalProcessOutOfHeapMemory("invalid array length");
  }
  return AllocateRawArray(FixedArray::SizeFor(length), allocation);
}

template <typename Impl>
HeapObject FactoryBase<Impl>::AllocateRawWeakArrayList(
    int capacity, AllocationType allocation) {
  if (capacity < 0 || capacity > WeakArrayList::kMaxCapacity) {
    impl()->FatalProcessOutOfHeapMemory("invalid array length");
  }
  return AllocateRawArray(WeakArrayList::SizeForCapacity(capacity), allocation);
}

template <typename Impl>
HeapObject FactoryBase<Impl>::NewWithImmortalMap(Map map,
                                                 AllocationType allocation) {
  return AllocateRawWithImmortalMap(map.instance_size(), allocation, map);
}

template <typename Impl>
HeapObject FactoryBase<Impl>::AllocateRawWithImmortalMap(
    int size, AllocationType allocation, Map map,
    AllocationAlignment alignment) {
  HeapObject result = AllocateRaw(size, allocation, alignment);
  result.set_map_after_allocation(map, SKIP_WRITE_BARRIER);
  return result;
}

template <typename Impl>
HeapObject FactoryBase<Impl>::AllocateRaw(int size, AllocationType allocation,
                                          AllocationAlignment alignment) {
  return impl()->AllocateRaw(size, allocation, alignment);
}

// Instantiate FactoryBase for the two variants we want.
template class EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT) FactoryBase<Factory>;
template class EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT)
    FactoryBase<OffThreadFactory>;

}  // namespace internal
}  // namespace v8
