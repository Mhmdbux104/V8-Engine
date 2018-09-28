// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/isolate-allocator.h"
#include "src/base/bounded-page-allocator.h"
#include "src/isolate.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

IsolateAllocator::IsolateAllocator(Mode mode)
    : page_allocator_(GetPlatformPageAllocator()) {
  if (mode == kAllocateInCppHeap) return;
  DCHECK_EQ(mode, kAllocateInV8Heap);

  v8::PageAllocator* platform_page_allocator = GetPlatformPageAllocator();

  {
    size_t reservation_size = size_t{4} * GB;
    size_t reservation_alignment = size_t{4} * GB;
    Address hint = RoundDown(
        reinterpret_cast<Address>(platform_page_allocator->GetRandomMmapAddr()),
        reservation_alignment);
    VirtualMemory reservation(platform_page_allocator, reservation_size,
                              reinterpret_cast<void*>(hint),
                              reservation_alignment);
    if (!reservation.IsReserved()) {
      // Can't use V8::FatalProcessOutOfMemory() because Isolate is not created
      // yet.
      // V8::FatalProcessOutOfMemory(nullptr,
      //                            "Failed to reserve memory for V8 isolate");
      FATAL("Failed to reserve memory for V8 isolate");
    }
    reservation_ = std::move(reservation);
  }

  // Simplify BoundedPageAllocator's life by configuring it to use same page
  // size as the Heap will use (MemoryChunk::kPageSize).
  size_t page_size = RoundUp(size_t{1} << kPageSizeBits,
                             platform_page_allocator->AllocatePageSize());

  page_allocator_instance_ = base::make_unique<base::BoundedPageAllocator>(
      platform_page_allocator, reservation_.address(), reservation_.size(),
      page_size);
  page_allocator_ = page_allocator_instance_.get();

  // Estimate required size.
  size_t required_size = sizeof(Isolate);

  // Reserve region for the IsolatAllocator allocations.
  Address committed_page =
      reinterpret_cast<Address>(page_allocator_->AllocatePages(
          reinterpret_cast<void*>(reservation_.address()), page_size,
          RoundUp(required_size, page_size), PageAllocator::kNoAccess));
  CHECK_EQ(committed_page, reservation_.address());

  // Make one page from the IsolateAllocation region writable.
  size_t commit_page_size =
      RoundUp(required_size, platform_page_allocator->CommitPageSize());
  // We are using |reservation_| directly here because |page_allocator_| has
  // bigger commit page size than we actually need.
  CHECK(reservation_.SetPermissions(committed_page, commit_page_size,
                                    PageAllocator::kReadWrite));

  committed_region_ = base::AddressRegion(committed_page, commit_page_size);
  allocation_top_ = committed_page;
}

void* IsolateAllocator::New(size_t size) {
  void* pointer;
  if (reservation_.IsReserved()) {
    // These allocations are not supposed to fail. The committed region must
    // be big enough to fulfill all the necessary allocations (their size
    // is statically known at compile time).
    CHECK(committed_region_.contains(allocation_top_, size));
    pointer = reinterpret_cast<void*>(allocation_top_);
    allocation_top_ += size;
  } else {
    pointer = ::operator new(size);
  }
  return pointer;
}

void IsolateAllocator::Delete(void* pointer) {
  if (reservation_.IsReserved()) {
    // The actual memory will be freed when the Isolate owning this
    // IsolateAllocator instance will die.
    if (reinterpret_cast<Address>(pointer) == committed_region_.begin()) {
      memset(pointer, 0, committed_region_.size());
    }
  } else {
    ::operator delete(pointer);
  }
}

}  // namespace internal
}  // namespace v8
