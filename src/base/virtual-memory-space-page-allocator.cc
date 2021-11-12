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
  return reinterpret_cast<void*>(
      vms_->AllocatePages(reinterpret_cast<Address>(hint), size, alignment,
                          static_cast<PagePermissions>(access)));
}

bool VirtualMemorySpacePageAllocator::FreePages(void* address, size_t size) {
  return vms_->FreePages(reinterpret_cast<Address>(address), size);
}

bool VirtualMemorySpacePageAllocator::ReleasePages(void* address, size_t size,
                                                   size_t new_size) {
  return vms_->ReleasePages(reinterpret_cast<Address>(address), size, new_size);
}

bool VirtualMemorySpacePageAllocator::SetPermissions(
    void* address, size_t size, PageAllocator::Permission access) {
  return vms_->SetPagePermissions(reinterpret_cast<Address>(address), size,
                                  static_cast<PagePermissions>(access));
}

bool VirtualMemorySpacePageAllocator::DiscardSystemPages(void* address,
                                                         size_t size) {
  return vms_->DiscardSystemPages(reinterpret_cast<Address>(address), size);
}

bool VirtualMemorySpacePageAllocator::DecommitPages(void* address,
                                                    size_t size) {
  return vms_->DecommitPages(reinterpret_cast<Address>(address), size);
}

}  // namespace base
}  // namespace v8
