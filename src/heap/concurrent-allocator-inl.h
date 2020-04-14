// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CONCURRENT_ALLOCATOR_INL_H_
#define V8_HEAP_CONCURRENT_ALLOCATOR_INL_H_

#include "src/heap/concurrent-allocator.h"

#include "src/heap/heap.h"
#include "src/heap/spaces-inl.h"

namespace v8 {
namespace internal {

AllocationResult ConcurrentAllocator::Allocate(AllocationSpace space,
                                               int object_size,
                                               AllocationAlignment alignment) {
  CHECK(FLAG_concurrent_allocation);
  switch (space) {
    case OLD_SPACE:
      return AllocateInOldSpace(object_size, alignment);
    default:
      UNREACHABLE();
  }
}

AllocationResult ConcurrentAllocator::AllocateInOldLab(
    int object_size, AllocationAlignment alignment) {
  AllocationResult allocation;
  if (!old_space_lab_.IsValid() && !EnsureOldLab()) {
    return AllocationResult::Retry(OLD_SPACE);
  }
  allocation = old_space_lab_.AllocateRawAligned(object_size, alignment);
  if (allocation.IsRetry()) {
    if (!EnsureOldLab()) {
      return AllocationResult::Retry(OLD_SPACE);
    } else {
      allocation = old_space_lab_.AllocateRawAligned(object_size, alignment);
      CHECK(!allocation.IsRetry());
    }
  }
  return allocation;
}

bool ConcurrentAllocator::EnsureOldLab() {
  LocalAllocationBuffer saved_lab_ = old_space_lab_;
  AllocationResult result = old_space_->AllocateSynchronizedBackground(
      kLabSize, kWordAligned, AllocationOrigin::kRuntime);
  old_space_lab_ =
      LocalAllocationBuffer::FromResult(local_heap_->heap(), result, kLabSize);
  if (old_space_lab_.IsValid()) {
    old_space_lab_.TryMerge(&saved_lab_);
    return true;
  }
  old_space_lab_ = saved_lab_;
  return false;
}

AllocationResult ConcurrentAllocator::AllocateInOldSpace(
    int object_size, AllocationAlignment alignment) {
  if (object_size > kMaxLabObjectSize) {
    return old_space_->AllocateSynchronizedBackground(
        object_size, alignment, AllocationOrigin::kRuntime);
  }
  return AllocateInOldLab(object_size, alignment);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CONCURRENT_ALLOCATOR_INL_H_
