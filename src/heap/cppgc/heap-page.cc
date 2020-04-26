// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-page.h"

#include "include/cppgc/internal/api-constants.h"
#include "src/base/logging.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-arena.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {

namespace {

Address AlignAddress(Address address, size_t alignment) {
  return reinterpret_cast<Address>(
      RoundUp(reinterpret_cast<uintptr_t>(address), alignment));
}

}  // namespace

STATIC_ASSERT(kPageSize == api_constants::kPageAlignment);

// static
BasePage* BasePage::FromPayload(void* payload) {
  return reinterpret_cast<BasePage*>(
      (reinterpret_cast<uintptr_t>(payload) & kPageBaseMask) + kGuardPageSize);
}

// static
const BasePage* BasePage::FromPayload(const void* payload) {
  return reinterpret_cast<const BasePage*>(
      (reinterpret_cast<uintptr_t>(const_cast<void*>(payload)) &
       kPageBaseMask) +
      kGuardPageSize);
}

BasePage::BasePage(Heap* heap, BaseArena* arena, bool is_large)
    : heap_(heap), arena_(arena), is_large_(is_large) {
  DCHECK_EQ(0u, (reinterpret_cast<uintptr_t>(this) - kGuardPageSize) &
                    kPageOffsetMask);
  DCHECK_EQ(reinterpret_cast<void*>(&heap_),
            FromPayload(this) + api_constants::kHeapOffset);
}

// static
NormalPage* NormalPage::Create(NormalPageArena* arena) {
  DCHECK(arena);
  Heap* heap = arena->GetRawHeap()->GetHeap();
  void* memory =
      heap->GetPageBackend()->AllocateNormalPageMemory(arena->Index());
  auto* normal_page = new (memory) NormalPage(heap, arena);
  arena->AddPage(normal_page);
  arena->GetFreeList().Add(
      {normal_page->PayloadStart(), normal_page->PayloadSize()});
  return normal_page;
}

// static
void NormalPage::Destroy(NormalPage* page) {
  DCHECK(page);
  BaseArena* arena = page->GetArena();
  DCHECK_EQ(arena->end(), std::find(arena->begin(), arena->end(), page));
  page->~NormalPage();
  PageBackend* backend = page->heap_->GetPageBackend();
  backend->FreeNormalPageMemory(arena->Index(),
                                reinterpret_cast<Address>(page));
}

NormalPage::NormalPage(Heap* heap, BaseArena* arena)
    : BasePage(heap, arena, /*is_large*/ false) {
  DCHECK_LT(kLargeObjectSizeThreshold,
            static_cast<size_t>(PayloadEnd() - PayloadStart()));
}

NormalPage::~NormalPage() = default;

Address NormalPage::PayloadStart() {
  return AlignAddress((reinterpret_cast<Address>(this + 1)),
                      kAllocationGranularity);
}

ConstAddress NormalPage::PayloadStart() const {
  return const_cast<NormalPage*>(this)->PayloadStart();
}

Address NormalPage::PayloadEnd() { return PayloadStart() + PayloadSize(); }

ConstAddress NormalPage::PayloadEnd() const {
  return const_cast<NormalPage*>(this)->PayloadEnd();
}

// static
size_t NormalPage::PayloadSize() {
  const size_t header_size =
      RoundUp(sizeof(NormalPage), kAllocationGranularity);
  return kPageSize - 2 * kGuardPageSize - header_size;
}

LargePage::LargePage(Heap* heap, BaseArena* arena, size_t size)
    : BasePage(heap, arena, /*is_large*/ true), payload_size_(size) {}

LargePage::~LargePage() = default;

// static
LargePage* LargePage::Create(LargePageArena* arena, size_t size) {
  DCHECK(arena);
  DCHECK_LE(kLargeObjectSizeThreshold, size);
  const size_t page_header_size =
      RoundUp(sizeof(LargePage), kAllocationGranularity);
  const size_t allocation_size = page_header_size + size;

  Heap* heap = arena->GetRawHeap()->GetHeap();
  void* memory =
      heap->GetPageBackend()->AllocateLargePageMemory(allocation_size);
  LargePage* page = new (memory) LargePage(heap, arena, size);
  arena->AddPage(page);
  return page;
}

// static
void LargePage::Destroy(LargePage* page) {
  DCHECK(page);
#if DEBUG
  BaseArena* arena = page->GetArena();
  DCHECK_EQ(arena->end(), std::find(arena->begin(), arena->end(), page));
#endif
  page->~LargePage();
  PageBackend* backend = page->heap_->GetPageBackend();
  backend->FreeLargePageMemory(reinterpret_cast<Address>(page));
}

HeapObjectHeader* LargePage::ObjectHeader() {
  return reinterpret_cast<HeapObjectHeader*>(PayloadStart());
}

const HeapObjectHeader* LargePage::ObjectHeader() const {
  return reinterpret_cast<const HeapObjectHeader*>(PayloadStart());
}

Address LargePage::PayloadStart() {
  return AlignAddress((reinterpret_cast<Address>(this + 1)),
                      kAllocationGranularity);
}

ConstAddress LargePage::PayloadStart() const {
  return const_cast<LargePage*>(this)->PayloadStart();
}

Address LargePage::PayloadEnd() { return PayloadStart() + PayloadSize(); }

ConstAddress LargePage::PayloadEnd() const {
  return const_cast<LargePage*>(this)->PayloadEnd();
}

}  // namespace internal
}  // namespace cppgc
