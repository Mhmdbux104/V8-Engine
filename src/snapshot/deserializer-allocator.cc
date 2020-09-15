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

Address DeserializerAllocator::Allocate(SnapshotSpace space, int size) {
#ifdef DEBUG
  if (previous_allocation_start_ != kNullAddress) {
    // Make sure that the previous allocation is initialized sufficiently to
    // be iterated over by the GC.
    Address object_address = previous_allocation_start_;
    Address previous_allocation_end =
        previous_allocation_start_ + previous_allocation_size_;
    while (object_address != previous_allocation_end) {
      int object_size = HeapObject::FromAddress(object_address).Size();
      DCHECK_GT(object_size, 0);
      DCHECK_LE(object_address + object_size, previous_allocation_end);
      object_address += object_size;
    }
  }
#endif

  HeapObject obj = heap_->AllocateRawWith<Heap::kRetryOrFail>(
      size,
      space == SnapshotSpace::kCode
          ? AllocationType::kCode
          : space == SnapshotSpace::kMap ? AllocationType::kMap
                                         : space == SnapshotSpace::kReadOnlyHeap
                                               ? AllocationType::kReadOnly
                                               : AllocationType::kOld,
      AllocationOrigin::kRuntime,
      space == SnapshotSpace::kCode ? AllocationAlignment::kCodeAligned
                                    : next_alignment_);
  Address address = obj.address();

#ifdef DEBUG
  previous_allocation_start_ = address;
  previous_allocation_size_ = size;
#endif

  return address;
}

}  // namespace internal
}  // namespace v8
