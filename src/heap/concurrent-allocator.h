// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CONCURRENT_ALLOCATOR_H_
#define V8_HEAP_CONCURRENT_ALLOCATOR_H_

#include "src/common/globals.h"
#include "src/heap/spaces.h"

namespace v8 {
namespace internal {

class LocalHeap;

// Allocator encapsulating thread-local allocation durning collection. Assumes
// that all other allocations also go through EvacuationAllocator.
class ConcurrentAllocator {
 public:
  static const int kLabSize = 4 * KB;
  static const int kMaxLabObjectSize = 2 * KB;

  explicit ConcurrentAllocator(Heap* heap, LocalHeap* local_heap)
      : local_heap_(local_heap),
        old_space_(heap->old_space()),
        old_space_lab_(LocalAllocationBuffer::InvalidBuffer()) {}

  inline AllocationResult Allocate(AllocationSpace space, int object_size,
                                   AllocationOrigin origin,
                                   AllocationAlignment alignment);

 private:
  inline AllocationResult AllocateInOldSpace(int object_size,
                                             AllocationOrigin origin,
                                             AllocationAlignment alignment);
  inline bool EnsureOldLab();
  inline AllocationResult AllocateInOldLab(int object_size,
                                           AllocationAlignment alignment);

  LocalHeap* const local_heap_;
  PagedSpace* const old_space_;
  LocalAllocationBuffer old_space_lab_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CONCURRENT_ALLOCATOR_H_
