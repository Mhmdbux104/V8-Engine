// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/bounded-page-allocator.h"

namespace v8 {
namespace internal {
namespace heap {

BoundedPageAllocator::BoundedPageAllocator(v8::PageAllocator* page_allocator,
                                           Address address, size_t size,
                                           size_t allocate_page_size)
    : allocate_page_size_(
          RoundUp(allocate_page_size, page_allocator->AllocatePageSize())),
      commit_page_size_(page_allocator->CommitPageSize()),
      page_allocator_(page_allocator),
      region_allocator_(address, size, allocate_page_size_) {
  CHECK_NOT_NULL(page_allocator);
  CHECK(IsAligned(allocate_page_size_, commit_page_size_));
}

void* BoundedPageAllocator::AllocatePages(void* hint, size_t size,
                                          size_t alignment,
                                          PageAllocator::Permission access) {
  base::LockGuard<base::Mutex> guard(&mutex_);
  alignment = RoundUp(alignment, region_allocator_.page_size());

  // Region allocator does not support alignments bigger than it's own
  // allocation alignment.
  CHECK_LE(alignment, allocate_page_size_);

  // TODO(ishell): Consider using randomized version here.
  Address address = region_allocator_.AllocateRegion(size);
  if (address == base::RegionAllocator::kAllocationFailure) {
    return nullptr;
  }
  CHECK(page_allocator_->SetPermissions(reinterpret_cast<void*>(address), size,
                                        access));
  return reinterpret_cast<void*>(address);
}

bool BoundedPageAllocator::FreePages(void* raw_address, size_t size) {
  base::LockGuard<base::Mutex> guard(&mutex_);

  Address address = reinterpret_cast<Address>(raw_address);
  size_t freed_size = region_allocator_.FreeRegion(address);
  if (freed_size != size) return false;
  return page_allocator_->SetPermissions(raw_address, size,
                                         PageAllocator::kNoAccess);
}

bool BoundedPageAllocator::ReleasePages(void* raw_address, size_t size,
                                        size_t new_size) {
  Address address = reinterpret_cast<Address>(raw_address);
  //#ifdef DEBUG
  {
    CHECK_LT(new_size, size);
    // There must be an allocated region not bigger than |size| at given
    // |address|.
    base::LockGuard<base::Mutex> guard(&mutex_);
    size_t used_region_size = region_allocator_.CheckRegion(address);
    CHECK_LE(size, used_region_size);
  }
  //#endif
  // Keep the region in "used" state just uncommit some pages.
  Address free_address = address + new_size;
  size_t free_size = size - new_size;
  return page_allocator_->SetPermissions(reinterpret_cast<void*>(free_address),
                                         free_size, PageAllocator::kNoAccess);
}

}  // namespace heap
}  // namespace internal
}  // namespace v8
