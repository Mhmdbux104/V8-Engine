// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_CODE_POINTER_INL_H_
#define V8_SANDBOX_CODE_POINTER_INL_H_

#include "include/v8-internal.h"
#include "src/base/atomic-utils.h"
#include "src/common/ptr-compr-inl.h"
#include "src/execution/isolate.h"
#include "src/sandbox/code-pointer-table-inl.h"
#include "src/sandbox/code-pointer.h"

namespace v8 {
namespace internal {

V8_INLINE void InitCodePointerField(Address field_address, Isolate* isolate,
                                    Address entrypoint, Address code_object) {
#ifdef V8_CODE_POINTER_SANDBOXING
  CodePointerTable::Space* space =
      ReadOnlyHeap::Contains(field_address)
          ? isolate->read_only_heap()->code_pointer_space()
          : isolate->heap()->code_pointer_space();
  Tagged_t compressed_code_object =
      V8HeapCompressionScheme::CompressObject(code_object);
  CodePointerHandle handle =
      GetProcessWideCodePointerTable()->AllocateAndInitializeEntry(
          space, entrypoint, compressed_code_object);
  // Use a Release_Store to ensure that the store of the pointer into the
  // table is not reordered after the store of the handle. Otherwise, other
  // threads may access an uninitialized table entry and crash.
  auto location = reinterpret_cast<ExternalPointerHandle*>(field_address);
  base::AsAtomic32::Release_Store(location, handle);
#else
  WriteCodePointerField(field_address, entrypoint);
#endif  // V8_CODE_POINTER_SANDBOXING
}

V8_INLINE Address ReadCodePointerField(Address field_address) {
#ifdef V8_CODE_POINTER_SANDBOXING
  // Handles may be written to objects from other threads so the handle needs
  // to be loaded atomically. We assume that the load from the table cannot
  // be reordered before the load of the handle due to the data dependency
  // between the two loads and therefore use relaxed memory ordering, but
  // technically we should use memory_order_consume here.
  auto location = reinterpret_cast<ExternalPointerHandle*>(field_address);
  CodePointerHandle handle = base::AsAtomic32::Relaxed_Load(location);
  return GetProcessWideCodePointerTable()->Get(handle);
#else
  return ReadMaybeUnalignedValue<Address>(field_address);
#endif  // V8_CODE_POINTER_SANDBOXING
}

V8_INLINE void WriteCodePointerField(Address field_address, Address value) {
#ifdef V8_CODE_POINTER_SANDBOXING
  // See comment above for why this is a Relaxed_Load.
  auto location = reinterpret_cast<ExternalPointerHandle*>(field_address);
  CodePointerHandle handle = base::AsAtomic32::Relaxed_Load(location);
  GetProcessWideCodePointerTable()->Set(handle, value);
#else
  WriteMaybeUnalignedValue<Address>(field_address, value);
#endif  // V8_CODE_POINTER_SANDBOXING
}

#ifdef V8_CODE_POINTER_SANDBOXING
V8_INLINE Address ReadCodeObjectField(PtrComprCageBase cage_base,
                                      Address field_address) {
  // Like above, here we assume that the load from the table cannot be
  // reordered before the load of the code object pointer due to the data
  // dependency between the two loads and therefore use relaxed memory
  // ordering, but technically we should use memory_order_consume here.
  auto location = reinterpret_cast<ExternalPointerHandle*>(field_address);
  CodePointerHandle handle = base::AsAtomic32::Relaxed_Load(location);
  Tagged_t compresed = GetProcessWideCodePointerTable()->GetCodeObject(handle);
  return V8HeapCompressionScheme::DecompressTagged(cage_base, compresed);
}
#endif  // V8_CODE_POINTER_SANDBOXING

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_CODE_POINTER_INL_H_
