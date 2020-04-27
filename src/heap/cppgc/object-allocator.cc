// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/object-allocator.h"
#include "src/heap/cppgc/object-allocator-inl.h"

#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-arena.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/sweeper.h"

namespace cppgc {
namespace internal {
namespace {

void* AllocateLargeObject(RawHeap* raw_heap, LargePageArena* arena, size_t size,
                          GCInfoIndex gcinfo) {
  // 1. Try to sweep large objects more than size bytes before allocating a new
  // large object.
  // TODO(chromium:1056170): Add lazy sweep.

  // 2. If we have failed in sweeping size bytes, we complete sweeping before
  // allocating this large object.
  raw_heap->GetHeap()->get_sweeper()->Complete(arena);

  LargePage* page = LargePage::Create(arena, size);
  auto* header = new (page->ObjectHeader())
      HeapObjectHeader(HeapObjectHeader::kLargeObjectSizeInHeader, gcinfo);

  return header->Payload();
}

}  // namespace

ObjectAllocator::ObjectAllocator(RawHeap* heap) : raw_heap_(heap) {}

void* ObjectAllocator::OutOfLineAllocate(NormalPageArena* arena, size_t size,
                                         GCInfoIndex gcinfo) {
  DCHECK_EQ(0, size & kAllocationMask);
  DCHECK_LE(kFreeListEntrySize, size);

  // 1. If this allocation is big enough, allocate a large object.
  if (size >= kLargeObjectSizeThreshold) {
    auto* large_arena = static_cast<LargePageArena*>(
        raw_heap_->Arena(RawHeap::ArenaType::kLarge));
    return AllocateLargeObject(raw_heap_, large_arena, size, gcinfo);
  }

  // 2. Try to allocate from the freelist.
  if (void* result = AllocateFromFreeList(arena, size, gcinfo)) {
    return result;
  }

  // 3. Lazily sweep pages of this heap until we find a freed area for
  // this allocation or we finish sweeping all pages of this heap.
  // TODO(chromium:1056170): Add lazy sweep.

  // 4. Complete sweeping.
  // TODO(chromium:1056170):
  raw_heap_->GetHeap()->get_sweeper()->Complete(arena);

  // 5. Add a new page to this heap.
  NormalPage::Create(arena);

  // 6. Try to allocate from the freelist. This allocation must succeed.
  void* result = AllocateFromFreeList(arena, size, gcinfo);
  CPPGC_CHECK(result);

  return result;
}

void* ObjectAllocator::AllocateFromFreeList(NormalPageArena* arena, size_t size,
                                            GCInfoIndex gcinfo) {
  const FreeList::Block entry = arena->GetFreeList().Allocate(size);
  if (!entry.address) return nullptr;

  arena->GetCurrentLAB().Set(entry.address, entry.size);
  return AllocateObjectOnArena(arena, size, gcinfo);
}

}  // namespace internal
}  // namespace cppgc
