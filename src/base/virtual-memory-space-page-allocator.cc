// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/virtual-memory-space-page-allocator.h"

namespace v8 {
namespace base {

VirtualMemorySpacePageAllocator::VirtualMemorySpacePageAllocator(
    v8::VirtualMemorySpace* vms)
    : vms_(vms) {}

void* VirtualMemorySpacePageAllocator::AllocatePages(
    void* hint, size_t size, size_t alignment,
    PageAllocator::Permission access) {
  return vms_->AllocatePages(
      hint, size, alignment,
      static_cast<VirtualMemorySpace::PagePermissions>(access));
}

bool VirtualMemorySpacePageAllocator::ReserveForSharedMemoryMapping(
    void* ptr, size_t size) {
  /*
Address address = reinterpret_cast<Address>(ptr);
DCHECK(IsAligned(address, allocate_page_size_));
DCHECK(IsAligned(size, commit_page_size_));

{
  MutexGuard guard(&mutex_);
  DCHECK(region_allocator_.contains(address, size));

  // Region allocator requires page size rather than commit size so just over-
  // allocate there since any extra space couldn't be used anyway.
  size_t region_size = RoundUp(size, allocate_page_size_);
  if (!region_allocator_.AllocateRegionAt(
          address, region_size, RegionAllocator::RegionState::kExcluded)) {
    return false;
  }
}

CHECK(page_allocator_->SetPermissions(ptr, size,
                                      PageAllocator::Permission::kNoAccess));
return true;
*/
  return false;
}

bool VirtualMemorySpacePageAllocator::FreePages(void* address, size_t size) {
  return vms_->FreePages(address, size);
}

bool VirtualMemorySpacePageAllocator::ReleasePages(void* address, size_t size,
                                                   size_t new_size) {
  return vms_->ReleasePages(address, size, new_size);
}

bool VirtualMemorySpacePageAllocator::SetPermissions(
    void* address, size_t size, PageAllocator::Permission access) {
  return vms_->SetPagePermissions(
      address, size, static_cast<VirtualMemorySpace::PagePermissions>(access));
}

bool VirtualMemorySpacePageAllocator::DiscardSystemPages(void* address,
                                                         size_t size) {
  return vms_->DiscardSystemPages(address, size);
}

bool VirtualMemorySpacePageAllocator::DecommitPages(void* address,
                                                    size_t size) {
  return vms_->DecommitPages(address, size);
}

}  // namespace base
}  // namespace v8
