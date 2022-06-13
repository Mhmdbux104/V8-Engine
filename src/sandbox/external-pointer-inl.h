// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_EXTERNAL_POINTER_INL_H_
#define V8_SANDBOX_EXTERNAL_POINTER_INL_H_

#include "include/v8-internal.h"
#include "src/execution/isolate.h"
#include "src/sandbox/external-pointer-table-inl.h"
#include "src/sandbox/external-pointer.h"

namespace v8 {
namespace internal {

#ifdef V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE Address DecodeSandboxedExternalPointer(
    const Isolate* isolate, ExternalPointer_t encoded_pointer,
    ExternalPointerTag tag, const ExternalPointerTable& external_table) {
  static_assert(kExternalPointerSize == kInt32Size);
  uint32_t index = encoded_pointer >> kExternalPointerIndexShift;
  return external_table.Get(index, tag);
}

#else

V8_INLINE Address
DecodeDirectExternalPointer(ExternalPointer_t encoded_pointer) {
  static_assert(kExternalPointerSize == kSystemPointerSize);
  return encoded_pointer;
}

#endif  // V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE Address DecodeExternalPointer(const Isolate* isolate,
                                        ExternalPointer_t encoded_pointer,
                                        ExternalPointerTag tag) {
  DCHECK(!IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  return DecodeSandboxedExternalPointer(isolate, encoded_pointer, tag,
                                        isolate->external_pointer_table());
#else
  return DecodeDirectExternalPointer(encoded_pointer);
#endif
}

V8_INLINE Address DecodeSharedExternalPointer(const Isolate* isolate,
                                              ExternalPointer_t encoded_pointer,
                                              ExternalPointerTag tag) {
  DCHECK(IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  return DecodeSandboxedExternalPointer(
      isolate, encoded_pointer, tag, isolate->shared_external_pointer_table());
#else
  return DecodeDirectExternalPointer(encoded_pointer);
#endif
}

V8_INLINE void InitExternalPointerField(Address field_address, Isolate* isolate,
                                        ExternalPointerTag tag) {
  InitExternalPointerField(field_address, isolate, kNullExternalPointer, tag);
}

V8_INLINE void InitSharedExternalPointerField(Address field_address,
                                              Isolate* isolate,
                                              ExternalPointerTag tag) {
  InitSharedExternalPointerField(field_address, isolate, kNullExternalPointer,
                                 tag);
}

#ifdef V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE void InitSandboxedExternalPointerField(
    Address field_address, Isolate* isolate, Address value,
    ExternalPointerTag tag, ExternalPointerTable* external_table) {
  ExternalPointer_t index = external_table->Allocate();
  external_table->Set(index, value, tag);
  index <<= kExternalPointerIndexShift;
  base::Memory<ExternalPointer_t>(field_address) = index;
}

#else

V8_INLINE void InitDirectExternalPointerField(Address field_address,
                                              Address value) {
  // Pointer compression causes types larger than kTaggedSize to be unaligned.
  constexpr bool v8_pointer_compression_unaligned =
      kExternalPointerSize > kTaggedSize;
  ExternalPointer_t encoded_value = static_cast<ExternalPointer_t>(value);
  if (v8_pointer_compression_unaligned) {
    base::WriteUnalignedValue<ExternalPointer_t>(field_address, encoded_value);
  } else {
    base::Memory<ExternalPointer_t>(field_address) = encoded_value;
  }
}

#endif  // V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE void InitExternalPointerField(Address field_address, Isolate* isolate,
                                        Address value, ExternalPointerTag tag) {
  DCHECK(!IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  InitSandboxedExternalPointerField(field_address, isolate, value, tag,
                                    &isolate->external_pointer_table());
#else
  InitDirectExternalPointerField(field_address, value);
#endif  // V8_SANDBOXED_EXTERNAL_POINTERS
}

V8_INLINE void InitSharedExternalPointerField(Address field_address,
                                              Isolate* isolate, Address value,
                                              ExternalPointerTag tag) {
  DCHECK(IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  InitSandboxedExternalPointerField(field_address, isolate, value, tag,
                                    &isolate->shared_external_pointer_table());
#else
  InitDirectExternalPointerField(field_address, value);
#endif  // V8_SANDBOXED_EXTERNAL_POINTERS
}

V8_INLINE ExternalPointer_t ReadRawExternalPointerField(Address field_address) {
  // Pointer compression causes types larger than kTaggedSize to be unaligned.
  constexpr bool v8_pointer_compression_unaligned =
      kExternalPointerSize > kTaggedSize;
  if (v8_pointer_compression_unaligned) {
    return base::ReadUnalignedValue<ExternalPointer_t>(field_address);
  } else {
    return base::Memory<ExternalPointer_t>(field_address);
  }
}

V8_INLINE void WriteRawExternalPointerField(Address field_address,
                                            ExternalPointer_t value) {
  // Pointer compression causes types larger than kTaggedSize to be unaligned.
  constexpr bool v8_pointer_compression_unaligned =
      kExternalPointerSize > kTaggedSize;
  if (v8_pointer_compression_unaligned) {
    base::WriteUnalignedValue<ExternalPointer_t>(field_address, value);
  } else {
    base::Memory<ExternalPointer_t>(field_address) = value;
  }
}

V8_INLINE Address ReadExternalPointerField(Address field_address,
                                           const Isolate* isolate,
                                           ExternalPointerTag tag) {
  ExternalPointer_t encoded_value = ReadRawExternalPointerField(field_address);
  return DecodeExternalPointer(isolate, encoded_value, tag);
}

V8_INLINE Address ReadSharedExternalPointerField(Address field_address,
                                                 const Isolate* isolate,
                                                 ExternalPointerTag tag) {
  ExternalPointer_t encoded_value = ReadRawExternalPointerField(field_address);
  return DecodeSharedExternalPointer(isolate, encoded_value, tag);
}

#ifdef V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE void WriteSandboxedExternalPointerField(
    Address field_address, Isolate* isolate, Address value,
    ExternalPointerTag tag, ExternalPointerTable* external_table) {
  ExternalPointer_t index = base::Memory<ExternalPointer_t>(field_address);
  index >>= kExternalPointerIndexShift;
  external_table->Set(index, value, tag);
}

#else

V8_INLINE void WriteDirectExternalPointerField(Address field_address,
                                               Address value) {
  // Pointer compression causes types larger than kTaggedSize to be unaligned.
  constexpr bool v8_pointer_compression_unaligned =
      kExternalPointerSize > kTaggedSize;
  ExternalPointer_t encoded_value = static_cast<ExternalPointer_t>(value);
  if (v8_pointer_compression_unaligned) {
    base::WriteUnalignedValue<ExternalPointer_t>(field_address, encoded_value);
  } else {
    base::Memory<ExternalPointer_t>(field_address) = encoded_value;
  }
}

#endif  // V8_SANDBOXED_EXTERNAL_POINTERS

V8_INLINE void WriteExternalPointerField(Address field_address,
                                         Isolate* isolate, Address value,
                                         ExternalPointerTag tag) {
  DCHECK(!IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  WriteSandboxedExternalPointerField(field_address, isolate, value, tag,
                                     &isolate->external_pointer_table());
#else
  WriteDirectExternalPointerField(field_address, value);
#endif  // V8_SANDBOXED_EXTERNAL_POINTERS
}

V8_INLINE void WriteSharedExternalPointerField(Address field_address,
                                               Isolate* isolate, Address value,
                                               ExternalPointerTag tag) {
  DCHECK(IsExternalPointerTagShareable(tag));
#ifdef V8_SANDBOXED_EXTERNAL_POINTERS
  WriteSandboxedExternalPointerField(field_address, isolate, value, tag,
                                     &isolate->shared_external_pointer_table());
#else
  WriteDirectExternalPointerField(field_address, value);
#endif  // V8_SANDBOXED_EXTERNAL_POINTERS
}

V8_INLINE bool IsExternalPointerTagShareable(ExternalPointerTag tag) {
  return (tag & kSharedExternalObjectMask) == kSharedExternalObjectTag;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_EXTERNAL_POINTER_INL_H_
