// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CONCURRENT_ALLOCATOR_H_
#define V8_HEAP_CONCURRENT_ALLOCATOR_H_

#include "src/base/optional.h"
#include "src/common/globals.h"
#include "src/heap/heap.h"
#include "src/heap/linear-allocation-area.h"
#include "src/heap/spaces.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

class LocalHeap;

class StressConcurrentAllocatorTask : public CancelableTask {
 public:
  explicit StressConcurrentAllocatorTask(Isolate* isolate)
      : CancelableTask(isolate), isolate_(isolate) {}

  void RunInternal() override;

  // Schedules task on background thread
  static void Schedule(Isolate* isolate);

 private:
  Isolate* isolate_;
};

// Concurrent allocator for allocation from background threads/tasks.
// Allocations are served from a TLAB if possible.
class ConcurrentAllocator {
 public:
  enum class Context {
    kGC,
    kNotGC,
  };

  static constexpr int kMinLabSize = 4 * KB;
  static constexpr int kMaxLabSize = 32 * KB;
  static constexpr int kMaxLabObjectSize = 2 * KB;

  ConcurrentAllocator(LocalHeap* local_heap, PagedSpace* space,
                      Context context);

  V8_INLINE AllocationResult AllocateRaw(int object_size,
                                         AllocationAlignment alignment,
                                         AllocationOrigin origin);

  void FreeLinearAllocationArea();
  void MakeLinearAllocationAreaIterable();
  void MarkLinearAllocationAreaBlack();
  void UnmarkLinearAllocationArea();

 private:
  static_assert(
      kMinLabSize > kMaxLabObjectSize,
      "LAB size must be larger than max LAB object size as the fast "
      "paths do not consider alignment. The assumption is that any object with "
      "size <= kMaxLabObjectSize will fit into a newly allocated LAB of size "
      "kLabSize after computing the alignment requirements.");

  V8_EXPORT_PRIVATE V8_INLINE AllocationResult
  AllocateInLabFastUnaligned(int size_in_bytes);

  V8_EXPORT_PRIVATE V8_INLINE AllocationResult
  AllocateInLabFastAligned(int size_in_bytes, AllocationAlignment alignment);

  V8_EXPORT_PRIVATE AllocationResult
  AllocateInLabSlow(int size_in_bytes, AllocationAlignment alignment,
                    AllocationOrigin origin);
  bool AllocateLab(AllocationOrigin origin);

  base::Optional<std::pair<Address, size_t>> AllocateFromSpaceFreeList(
      size_t min_size_in_bytes, size_t max_size_in_bytes,
      AllocationOrigin origin);

  V8_EXPORT_PRIVATE AllocationResult
  AllocateOutsideLab(int size_in_bytes, AllocationAlignment alignment,
                     AllocationOrigin origin);

  bool IsBlackAllocationEnabled() const;

  // Checks whether the LAB is currently in use.
  V8_INLINE bool IsLabValid() { return lab_.top() != kNullAddress; }

  // Resets the LAB.
  void ResetLab() { lab_ = LinearAllocationArea(kNullAddress, kNullAddress); }

  // Installs a filler object between the LABs top and limit pointers.
  void MakeLabIterable();

  // Returns the Heap of space_. This might differ from the LocalHeap's Heap for
  // shared spaces.
  Heap* owning_heap() const { return owning_heap_; }

  LocalHeap* const local_heap_;
  PagedSpace* const space_;
  Heap* const owning_heap_;
  LinearAllocationArea lab_;
  const Context context_;
};

class MainAllocator {
 public:
  MainAllocator(Heap* heap, PagedSpace* space);

  V8_INLINE AllocationResult AllocateRaw(int object_size,
                                         AllocationAlignment alignment,
                                         AllocationOrigin origin);

  void FreeLinearAllocationArea();
  void MakeLinearAllocationAreaIterable();
  void MarkLinearAllocationAreaBlack();
  void UnmarkLinearAllocationArea();

  void AdvanceAllocationObservers();
  void MarkLabStartInitialized();

  void AddAllocationObserver(AllocationObserver* observer);
  void RemoveAllocationObserver(AllocationObserver* observer);

  void PauseAllocationObservers();
  void ResumeAllocationObservers();

  void UpdateInlineAllocationLimit();
  void SetTopAndLimit(Address start, Address limit, Address end);
  void DecreaseLimit(Address new_limit);
  // Updates the current lab limit without updating top, original_top or
  // original_limit.
  void SetLimit(Address limit);

  Address ComputeLimit(Address start, Address end, size_t min_size) const;
  bool SupportsAllocationObserver() const;

 private:
  bool SupportsExtendingLAB() const;

  // Returns the allocation pointer in this space.
  Address top() const { return allocation_info_.top(); }
  Address limit() const { return allocation_info_.limit(); }

  Address original_top_acquire() const {
    return linear_area_original_data_.get_original_top_acquire();
  }
  Address original_limit_relaxed() const {
    return linear_area_original_data_.get_original_limit_relaxed();
  }

  base::SharedMutex* linear_area_lock() {
    return linear_area_original_data_.linear_area_lock();
  }

  AllocationSpace identity() const;
  bool is_compaction_space() const;

  Heap* heap() const { return heap_; }

  Heap* heap_;
  PagedSpace* space_;
  LinearAllocationArea allocation_info_;
  LinearAreaOriginalData linear_area_original_data_;
  AllocationCounter allocation_counter_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CONCURRENT_ALLOCATOR_H_
