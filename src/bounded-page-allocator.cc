// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/bounded-page-allocator.h"

#include "src/base/bits.h"
#include "src/base/list.h"
#include "src/ostreams.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

BoundedPageAllocator::BoundedPageAllocator(size_t memory_region_size,
                                           size_t memory_region_alignment,
                                           size_t page_size)
    : virtual_memory_(memory_region_size, nullptr, memory_region_alignment),
      region_allocator_(virtual_memory_.address(), virtual_memory_.size(),
                        page_size),
      used_region_end_watermark_(virtual_memory_.address()),
      committed_region_end_watermark_(virtual_memory_.address()) {
  if (!virtual_memory_.IsReserved()) {
    FATAL("BoundedPageAllocator can't reserve a region");
  }
}

BoundedPageAllocator::~BoundedPageAllocator() {
  if (address() < committed_region_end_watermark_) {
    // Return cached committed pages to the system.
    size_t size = committed_region_end_watermark_ - address();
    CHECK(virtual_memory_.SetPermissions(address(), size,
                                         PageAllocator::kNoAccess));
  }
}

void* BoundedPageAllocator::AllocatePages(size_t* size) {
  DCHECK_NOT_NULL(size);

  base::LockGuard<base::Mutex> guard(&mutex_);

  Address address = region_allocator_.AllocateRegion(size);
  if (address == RegionAllocator::kAllocationFailure) return nullptr;
  Address end = address + *size;
  // Update used region watermark.
  used_region_end_watermark_ = Max(used_region_end_watermark_, end);

  if (end <= committed_region_end_watermark_) {
    // The pages are already committed, don't bother the OS.
    return reinterpret_cast<void*>(address);
  }
  Address uncommitted_region_start =
      Max(address, committed_region_end_watermark_);
  size_t uncommitted_region_size = end - uncommitted_region_start;

  CHECK(virtual_memory_.SetPermissions(uncommitted_region_start, uncommitted_region_size,
                                       PageAllocator::kReadWrite));

  if (address <= committed_region_end_watermark_) {
    // We are contiguously expanding the committed page region, update the high
    // watermark.
    committed_region_end_watermark_ = end;
  }
//  PrintF("AllocatePages: address: %p, size: %ld, watermark: %p\n",
//         reinterpret_cast<void*>(address), *size, reinterpret_cast<void*>(committed_region_end_watermark_));

  return reinterpret_cast<void*>(address);
}

void BoundedPageAllocator::FreePages(void* memory) {
  base::LockGuard<base::Mutex> guard(&mutex_);

  Address address = reinterpret_cast<Address>(memory);
  size_t size = region_allocator_.FreeRegion(address);
  Address end = address + size;
  DCHECK_LE(end, virtual_memory_.end());

  if (address < used_region_end_watermark_ &&
      used_region_end_watermark_ <= end) {
    // We are freeing pages at the end of used region, so update the watermark.
    used_region_end_watermark_ = address;
  }

  if (end <= committed_region_end_watermark_) {
    // The whole segment is below the committed watermark, keep the pages
    // committed.
    return;
  }
  CHECK_LT(committed_region_end_watermark_, address);
  address = Max(address, committed_region_end_watermark_);
  CHECK(
      virtual_memory_.SetPermissions(address, size, PageAllocator::kNoAccess));
//  PrintF("FreePages: address: %p, size: %ld\n",
//         reinterpret_cast<void*>(address), size);
  USE(size);
}

}  // namespace internal
}  // namespace v8
