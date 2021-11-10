// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/virtual-memory-sub-space.h"

#include "src/base/platform/platform.h"
#include "src/base/platform/wrappers.h"

namespace v8 {
namespace base {

VirtualMemorySubSpace::VirtualMemorySubSpace(
    OS::AddressSpaceReservation reservation, VirtualMemorySpace* parent_space)
    : reservation_(reservation),
      parent_space_(parent_space),
      region_allocator_(reinterpret_cast<Address>(reservation.base()),
                        reservation.size(), parent_space_->PageSize()) {}

void* VirtualMemorySubSpace::AllocatePages(void* hint, size_t size,
                                           size_t alignment,
                                           PagePermissions permissions) {
  MutexGuard guard(&mutex_);

  void* region = AllocateRegion(hint, size, alignment);
  if (!region) return nullptr;

  if (!OS::ReplaceReservedRegionWithPrivateMapping(
          reservation_, region, size,
          static_cast<base::OS::MemoryPermission>(permissions))) {
    // This most likely means that we ran out of memory.
    CHECK(FreeRegion(region, size));
    return nullptr;
  }

  return region;
}

bool VirtualMemorySubSpace::AllocatePagesAt(void* address, size_t size,
                                            PagePermissions permissions) {
  if (!region_allocator_.AllocateRegionAt(reinterpret_cast<Address>(address),
                                          size)) {
    return false;
  }
  if (!OS::ReplaceReservedRegionWithPrivateMapping(
          reservation_, address, size,
          static_cast<base::OS::MemoryPermission>(permissions))) {
    // This most likely means that we ran out of memory.
    CHECK(FreeRegion(address, size));
    return false;
  }

  return true;
}

bool VirtualMemorySubSpace::FreePages(void* address, size_t size) {
  if (!FreeRegion(address, size)) return false;
  CHECK(OS::UnmapPrivateMappingInReservedAddressSpace(reservation_, address,
                                                      size));
  return true;
}

bool VirtualMemorySubSpace::SetPagePermissions(void* address, size_t size,
                                               PagePermissions permissions) {
  return OS::SetPermissions(
      address, size, static_cast<base::OS::MemoryPermission>(permissions));
}

std::unique_ptr<v8::VirtualMemorySpace> VirtualMemorySubSpace::AllocateSubSpace(
    void* hint, size_t size, size_t alignment) {
  MutexGuard guard(&mutex_);

  void* region = AllocateRegion(hint, size, alignment);
  if (!region) return nullptr;

  OS::AddressSpaceReservation reservation =
      OS::CreateSubReservation(reservation_, region, size);
  if (!reservation) {
    CHECK(FreeRegion(region, size));
    return nullptr;
  }
  return std::unique_ptr<v8::VirtualMemorySpace>(
      new VirtualMemorySubSpace(reservation, this));
}

bool VirtualMemorySubSpace::ReleasePages(void* address, size_t size,
                                         size_t new_size) {
  DCHECK_LT(new_size, size);
  return base::OS::Release(reinterpret_cast<uint8_t*>(address) + new_size,
                           size - new_size);
}

bool VirtualMemorySubSpace::DiscardSystemPages(void* address, size_t size) {
  return base::OS::DiscardSystemPages(address, size);
}

bool VirtualMemorySubSpace::DecommitPages(void* address, size_t size) {
  return base::OS::DecommitPages(address, size);
}

// Caller must hold mutex_.
void* VirtualMemorySubSpace::AllocateRegion(void* hint, size_t size,
                                            size_t alignment) {
  DCHECK(IsAligned(alignment, region_allocator_.page_size()));
  DCHECK(IsAligned(alignment, PageSize()));

  Address address = RegionAllocator::kAllocationFailure;

  Address hint_address = reinterpret_cast<Address>(hint);
  if (hint_address && IsAligned(hint_address, alignment) &&
      region_allocator_.contains(hint_address, size)) {
    if (region_allocator_.AllocateRegionAt(hint_address, size)) {
      address = hint_address;
    }
  }

  if (address == RegionAllocator::kAllocationFailure) {
    if (alignment <= PageSize()) {
      // TODO(ishell): Consider using randomized version here.
      address = region_allocator_.AllocateRegion(size);
    } else {
      address = region_allocator_.AllocateAlignedRegion(size, alignment);
    }
  }

  if (address == RegionAllocator::kAllocationFailure) {
    return nullptr;
  }
  return reinterpret_cast<void*>(address);
}

// Caller must hold mutex_.
bool VirtualMemorySubSpace::FreeRegion(void* address, size_t size) {
  return region_allocator_.FreeRegion(reinterpret_cast<Address>(address)) ==
         size;
}

}  // namespace base
}  // namespace v8
