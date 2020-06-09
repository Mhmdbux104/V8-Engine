// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/object-allocator.h"

#include "src/base/macros.h"
#include "src/heap/cppgc/free-list.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap-space.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/object-allocator-inl.h"
#include "src/heap/cppgc/object-start-bitmap.h"
#include "src/heap/cppgc/page-memory.h"
#include "src/heap/cppgc/stats-collector.h"
#include "src/heap/cppgc/sweeper.h"

namespace cppgc {
namespace internal {
namespace {

void DropLinearAllocationBuffer(
    const NormalPageSpace::LinearAllocationBuffer& lab, FreeList* free_list,
    StatsCollector* stats_collector) {
  DCHECK_NOT_NULL(lab.start());
  DCHECK_LT(0u, lab.size());
  free_list->Add({lab.start(), lab.size()});
  NormalPage::From(BasePage::FromPayload(lab.start()))
      ->object_start_bitmap()
      .SetBit(lab.start());
  stats_collector->NotifyExplicitFree(lab.size());
}

void* AllocateLargeObject(RawHeap* raw_heap, LargePageSpace* space,
                          StatsCollector* stats_collector, size_t size,
                          GCInfoIndex gcinfo) {
  LargePage* page = LargePage::Create(space, size);
  auto* header = new (page->ObjectHeader())
      HeapObjectHeader(HeapObjectHeader::kLargeObjectSizeInHeader, gcinfo);

  stats_collector->NotifyAllocation(size);

  return header->Payload();
}

}  // namespace

ObjectAllocator::ObjectAllocator(RawHeap* heap, StatsCollector* stats_collector)
    : raw_heap_(heap), stats_collector_(stats_collector) {}

void* ObjectAllocator::OutOfLineAllocate(NormalPageSpace* space, size_t size,
                                         GCInfoIndex gcinfo) {
  void* memory = OutOfLineAllocateImpl(space, size, gcinfo);
  stats_collector_->NotifySafePointForConservativeCollection();
  return memory;
}

void* ObjectAllocator::OutOfLineAllocateImpl(NormalPageSpace* space,
                                             size_t size, GCInfoIndex gcinfo) {
  DCHECK_EQ(0, size & kAllocationMask);
  DCHECK_LE(kFreeListEntrySize, size);

  // 1. If this allocation is big enough, allocate a large object.
  if (size >= kLargeObjectSizeThreshold) {
    auto* large_space = LargePageSpace::From(
        raw_heap_->Space(RawHeap::RegularSpaceType::kLarge));
    return AllocateLargeObject(raw_heap_, large_space, stats_collector_, size,
                               gcinfo);
  }

  // 2. Try to allocate from the freelist.
  if (void* result = AllocateFromFreeList(space, size, gcinfo)) {
    return result;
  }

  // 3. Lazily sweep pages of this heap until we find a freed area for
  // this allocation or we finish sweeping all pages of this heap.
  // TODO(chromium:1056170): Add lazy sweep.

  // 4. Complete sweeping.
  raw_heap_->heap()->sweeper().Finish();

  // 5. Add a new page to this heap.
  NormalPage::Create(space);

  // 6. Try to allocate from the freelist. This allocation must succeed.
  void* result = AllocateFromFreeList(space, size, gcinfo);
  CPPGC_CHECK(result);

  return result;
}

void* ObjectAllocator::AllocateFromFreeList(NormalPageSpace* space, size_t size,
                                            GCInfoIndex gcinfo) {
  const FreeList::Block entry = space->free_list().Allocate(size);
  if (!entry.address) return nullptr;

  auto& current_lab = space->linear_allocation_buffer();
  if (current_lab.size()) {
    DropLinearAllocationBuffer(current_lab, &space->free_list(),
                               stats_collector_);
  }

  current_lab.Set(static_cast<Address>(entry.address), entry.size);
  stats_collector_->NotifyAllocation(current_lab.size());
  NormalPage::From(BasePage::FromPayload(current_lab.start()))
      ->object_start_bitmap()
      .ClearBit(current_lab.start());
  return AllocateObjectOnSpace(space, size, gcinfo);
}

void ObjectAllocator::ResetLinearAllocationBuffers() {
  class Resetter : public HeapVisitor<Resetter> {
   public:
    explicit Resetter(StatsCollector* stats) : stats_collector_(stats) {}

    bool VisitLargePageSpace(LargePageSpace*) { return true; }

    bool VisitNormalPageSpace(NormalPageSpace* space) {
      auto& current_lab = space->linear_allocation_buffer();
      if (current_lab.size()) {
        DropLinearAllocationBuffer(current_lab, &space->free_list(),
                                   stats_collector_);
        current_lab.Set(nullptr, 0);
      }
      return true;
    }

   private:
    StatsCollector* stats_collector_;
  } visitor(stats_collector_);

  visitor.Traverse(raw_heap_);
}

}  // namespace internal
}  // namespace cppgc
