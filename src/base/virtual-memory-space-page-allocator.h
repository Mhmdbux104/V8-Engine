// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VIRTUAL_MEMORY_SPACE_PAGE_ALLOCATOR_H_
#define V8_BASE_VIRTUAL_MEMORY_SPACE_PAGE_ALLOCATOR_H_

#include "include/v8-platform.h"
#include "src/base/base-export.h"

namespace v8 {
namespace base {

// This class bridges a VirtualMemorySpace, the future memory management API, to
// a PageAllocator, the current API.
class V8_BASE_EXPORT VirtualMemorySpacePageAllocator
    : public v8::PageAllocator {
 public:
  using Address = uintptr_t;

  explicit VirtualMemorySpacePageAllocator(v8::VirtualMemorySpace* vms);

  VirtualMemorySpacePageAllocator(const VirtualMemorySpacePageAllocator&) =
      delete;
  VirtualMemorySpacePageAllocator& operator=(
      const VirtualMemorySpacePageAllocator&) = delete;
  ~VirtualMemorySpacePageAllocator() override = default;

  size_t AllocatePageSize() override { return vms_->PageSize(); }

  size_t CommitPageSize() override { return vms_->PageSize(); }

  void SetRandomMmapSeed(int64_t seed) override { vms_->SetRandomSeed(seed); }

  void* GetRandomMmapAddr() override { return vms_->GetRandomPageAddress(); }

  void* AllocatePages(void* hint, size_t size, size_t alignment,
                      Permission access) override;

  bool ReserveForSharedMemoryMapping(void* address, size_t size) override;

  // Allocates pages at given address, returns true on success.
  bool AllocatePagesAt(Address address, size_t size, Permission access);

  bool FreePages(void* address, size_t size) override;

  bool ReleasePages(void* address, size_t size, size_t new_size) override;

  bool SetPermissions(void* address, size_t size, Permission access) override;

  bool DiscardSystemPages(void* address, size_t size) override;

  bool DecommitPages(void* address, size_t size) override;

 private:
  // Client of this class must keep the VirtualMemorySpace alive during the
  // lifetime of this instance.
  v8::VirtualMemorySpace* vms_;
};

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_VIRTUAL_MEMORY_SPACE_PAGE_ALLOCATOR_H_
