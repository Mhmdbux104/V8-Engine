// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_READ_ONLY_HEAP_INL_H_
#define V8_HEAP_READ_ONLY_HEAP_INL_H_

#include "src/common/ptr-compr.h"
#include "src/execution/isolate-utils-inl.h"
#include "src/execution/isolate-utils.h"
#include "src/heap/read-only-heap.h"
#include "src/roots/roots-inl.h"
#include "v8-internal.h"

namespace v8 {
namespace internal {

// static
ReadOnlyRoots ReadOnlyHeap::GetReadOnlyRoots(HeapObject object) {
#ifdef V8_COMPRESS_POINTERS_IN_ISOLATE_CAGE
  return ReadOnlyRoots(
      Isolate::FromRootAddress(GetIsolateRootAddress(object.ptr())));
#else
#ifdef V8_SHARED_RO_HEAP
  // This fails if we are creating heap objects and the roots haven't yet been
  // copied into the read-only heap.
  auto* shared_ro_heap = SoleReadOnlyHeap::shared_ro_heap_;
  if (shared_ro_heap != nullptr && shared_ro_heap->init_complete_) {
    return ReadOnlyRoots(shared_ro_heap->read_only_roots_,
                         shared_ro_heap->cage_base_);
  }
#endif  // V8_SHARED_RO_HEAP
  return ReadOnlyRoots(GetHeapFromWritableObject(object));
#endif  // V8_COMPRESS_POINTERS
}

ReadOnlyRoots ReadOnlyHeap::GetReadOnlyRoots(HeapObject object,
                                             PtrComprCageBase cage_base) {
#ifdef V8_COMPRESS_POINTERS_IN_ISOLATE_CAGE
  return ReadOnlyRoots(
      Isolate::FromRootAddress(GetIsolateRootAddress(object.ptr())));
#else
#ifdef V8_SHARED_RO_HEAP
  // This fails if we are creating heap objects and the roots haven't yet been
  // copied into the read-only heap.
  auto* shared_ro_heap = SoleReadOnlyHeap::shared_ro_heap_;
  if (shared_ro_heap != nullptr && shared_ro_heap->init_complete_) {
    if (cage_base.address() == kNullAddress) {
      cage_base =
          PtrComprCageBase(V8HeapCompressionScheme::GetPtrComprCageBaseAddress(
              object.address()));
    }
    return ReadOnlyRoots(shared_ro_heap->read_only_roots_, cage_base);
  }
#endif  // V8_SHARED_RO_HEAP
  return ReadOnlyRoots(GetHeapFromWritableObject(object));
#endif  // V8_COMPRESS_POINTERS
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_READ_ONLY_HEAP_INL_H_
