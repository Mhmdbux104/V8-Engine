// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/deserializer-allocator.h"

#include "src/common/globals.h"
#include "src/heap/heap-inl.h"  // crbug.com/v8/8499
#include "src/heap/memory-chunk.h"
#include "src/roots/roots.h"
#include "src/snapshot/references.h"

namespace v8 {
namespace internal {

void DeserializerAllocator::Initialize(Heap* heap) {
  heap_ = heap;
}

namespace {
AllocationType SpaceToType(SnapshotSpace space) {
  switch (space) {
    case SnapshotSpace::kCode:
      return AllocationType::kCode;
    case SnapshotSpace::kMap:
      return AllocationType::kMap;
    case SnapshotSpace::kOld:
      return AllocationType::kOld;
    case SnapshotSpace::kReadOnlyHeap:
      return AllocationType::kReadOnly;
  }
}
}  // namespace

Address DeserializerAllocator::Allocate(SnapshotSpace space, int size,
                                        AllocationAlignment alignment) {
#ifdef DEBUG
  if (!previous_allocation_obj_.is_null()) {
    // Make sure that the previous object is initialized sufficiently to
    // be iterated over by the GC.
    int object_size = previous_allocation_obj_->Size();
    DCHECK_LE(object_size, previous_allocation_size_);
  }
#endif

  HeapObject obj = heap_->AllocateRawWith<Heap::kRetryOrFail>(
      size, SpaceToType(space), AllocationOrigin::kRuntime,
      space == SnapshotSpace::kCode ? AllocationAlignment::kCodeAligned
                                    : alignment);
  Address address = obj.address();

#ifdef DEBUG
  previous_allocation_obj_ = handle(obj, heap_->isolate());
  previous_allocation_size_ = size;
#endif

  return address;
}

}  // namespace internal
}  // namespace v8
