// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/virtual-memory-space.h"

#include "include/v8-platform.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/wrappers.h"
#include "src/base/virtual-memory-sub-space.h"

namespace v8 {
namespace base {

#define STATIC_ASSERT_ENUM(a, b)                            \
  static_assert(static_cast<int>(a) == static_cast<int>(b), \
                "mismatching enum: " #a)

STATIC_ASSERT_ENUM(VirtualMemorySpace::PagePermissions::kNoAccess,
                   base::OS::MemoryPermission::kNoAccess);
STATIC_ASSERT_ENUM(VirtualMemorySpace::PagePermissions::kReadWrite,
                   base::OS::MemoryPermission::kReadWrite);
STATIC_ASSERT_ENUM(VirtualMemorySpace::PagePermissions::kReadWriteExecute,
                   base::OS::MemoryPermission::kReadWriteExecute);
STATIC_ASSERT_ENUM(VirtualMemorySpace::PagePermissions::kReadExecute,
                   base::OS::MemoryPermission::kReadExecute);
STATIC_ASSERT_ENUM(VirtualMemorySpace::PagePermissions::kNoAccessWillJitLater,
                   base::OS::MemoryPermission::kNoAccessWillJitLater);

#undef STATIC_ASSERT_ENUM

VirtualMemorySpace::VirtualMemorySpace()
    : page_size_(base::OS::CommitPageSize()) {}

void VirtualMemorySpace::SetRandomSeed(int64_t seed) {
  base::OS::SetRandomMmapSeed(seed);
}

void* VirtualMemorySpace::GetRandomPageAddress() {
  return base::OS::GetRandomMmapAddr();
}

void* VirtualMemorySpace::AllocatePages(void* hint, size_t size,
                                        size_t alignment,
                                        PagePermissions access) {
#if !V8_HAS_PTHREAD_JIT_WRITE_PROTECT
  // kNoAccessWillJitLater is only used on Apple Silicon. Map it to regular
  // kNoAccess on other platforms, so code doesn't have to handle both enum
  // values.
  if (access == PagePermissions::kNoAccessWillJitLater) {
    access = PagePermissions::kNoAccess;
  }
#endif
  return base::OS::Allocate(hint, size, alignment,
                            static_cast<base::OS::MemoryPermission>(access));
}

bool VirtualMemorySpace::FreePages(void* address, size_t size) {
  return base::OS::Free(address, size);
}

bool VirtualMemorySpace::SetPagePermissions(void* address, size_t size,
                                            PagePermissions access) {
  return base::OS::SetPermissions(
      address, size, static_cast<base::OS::MemoryPermission>(access));
}

bool VirtualMemorySpace::CanAllocateSubSpaces() { return true; }

std::unique_ptr<v8::VirtualMemorySpace> VirtualMemorySpace::AllocateSubSpace(
    void* hint, size_t size, size_t alignment) {
  base::OS::AddressSpaceReservation reservation =
      OS::ReserveVirtualAddressSpace(hint, size, alignment);
  if (!reservation) return nullptr;
  return std::unique_ptr<v8::VirtualMemorySpace>(
      new VirtualMemorySubSpace(reservation, this));
}

bool VirtualMemorySpace::ReleasePages(void* address, size_t size,
                                      size_t new_size) {
  DCHECK_LT(new_size, size);
  return base::OS::Release(reinterpret_cast<uint8_t*>(address) + new_size,
                           size - new_size);
}

bool VirtualMemorySpace::DiscardSystemPages(void* address, size_t size) {
  return base::OS::DiscardSystemPages(address, size);
}

bool VirtualMemorySpace::DecommitPages(void* address, size_t size) {
  return base::OS::DecommitPages(address, size);
}

}  // namespace base
}  // namespace v8
