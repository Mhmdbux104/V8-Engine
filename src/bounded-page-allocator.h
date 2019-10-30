// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BOUNDED_PAGE_ALLOCATOR_H_
#define V8_BOUNDED_PAGE_ALLOCATOR_H_

#include <set>
#include <unordered_map>

#include "include/v8-platform.h"
#include "src/allocation.h"
#include "src/base/list.h"
#include "src/base/platform/mutex.h"
#include "src/region-allocator.h"

namespace v8 {
namespace internal {

// Manages page allocation inside reserved virtual address space region.
// Thread-safe.
class BoundedPageAllocator {
 public:
  BoundedPageAllocator(size_t memory_region_size,
                       size_t memory_region_alignment, size_t page_size);
  ~BoundedPageAllocator();

  Address address() const { return virtual_memory_.address(); }
  Address end() const { return virtual_memory_.end(); }
  size_t size() const { return virtual_memory_.size(); }

  // Allocates pages with R/W access.
  void* AllocatePages(size_t* size);

  void FreePages(void* memory);

 private:
  base::Mutex mutex_;

  VirtualMemory virtual_memory_;
  RegionAllocator region_allocator_;
  // The approximation of max of ends of all allocated regions, so that
  // it's guaranteed that there are no allocated pages after
  // |used_region_end_watermark_|.
  Address used_region_end_watermark_;
  // The end of contiguous region of committed pages.
  Address committed_region_end_watermark_;

  DISALLOW_COPY_AND_ASSIGN(BoundedPageAllocator);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BOUNDED_PAGE_ALLOCATOR_H_
