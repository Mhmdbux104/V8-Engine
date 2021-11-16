// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/virtual-memory-space.h"

#include "include/v8-platform.h"
#include "src/base/bits.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/wrappers.h"

namespace v8 {
namespace base {

#define STATIC_ASSERT_ENUM(a, b)                            \
  static_assert(static_cast<int>(a) == static_cast<int>(b), \
                "mismatching enum: " #a)

STATIC_ASSERT_ENUM(PagePermissions::kNoAccess,
                   base::OS::MemoryPermission::kNoAccess);
STATIC_ASSERT_ENUM(PagePermissions::kReadWrite,
                   base::OS::MemoryPermission::kReadWrite);
STATIC_ASSERT_ENUM(PagePermissions::kReadWriteExecute,
                   base::OS::MemoryPermission::kReadWriteExecute);
STATIC_ASSERT_ENUM(PagePermissions::kReadExecute,
                   base::OS::MemoryPermission::kReadExecute);

#undef STATIC_ASSERT_ENUM

VirtualMemorySpace::VirtualMemorySpace()
    : page_size_(base::OS::CommitPageSize()),
      allocation_granularity_(base::OS::AllocatePageSize()) {
#if V8_OS_WIN
  // On Windows, this additional step is required to lookup the VirtualAlloc2
  // and friends functions.
  OS::EnsureWin32MemoryAPILoaded();
#endif
  DCHECK(bits::IsPowerOfTwo(PageSize()));
  DCHECK(bits::IsPowerOfTwo(AllocationGranularity()));
  DCHECK_GE(AllocationGranularity(), PageSize());
  DCHECK(IsAligned(AllocationGranularity(), PageSize()));
}

void VirtualMemorySpace::SetRandomSeed(int64_t seed) {
  base::OS::SetRandomMmapSeed(seed);
}

Address VirtualMemorySpace::GetRandomPageAddress() {
  return reinterpret_cast<Address>(base::OS::GetRandomMmapAddr());
}

Address VirtualMemorySpace::AllocatePages(Address hint, size_t size,
                                          size_t alignment,
                                          PagePermissions permissions) {
  DCHECK(IsAligned(alignment, AllocationGranularity()));
  DCHECK(IsAligned(hint, alignment));
  DCHECK(IsAligned(size, AllocationGranularity()));

  return reinterpret_cast<Address>(
      base::OS::Allocate(reinterpret_cast<void*>(hint), size, alignment,
                         static_cast<base::OS::MemoryPermission>(permissions)));
}

bool VirtualMemorySpace::FreePages(Address address, size_t size) {
  DCHECK(IsAligned(address, AllocationGranularity()));
  DCHECK(IsAligned(size, AllocationGranularity()));

  return base::OS::Free(reinterpret_cast<void*>(address), size);
}

bool VirtualMemorySpace::SetPagePermissions(Address address, size_t size,
                                            PagePermissions permissions) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return base::OS::SetPermissions(
      reinterpret_cast<void*>(address), size,
      static_cast<base::OS::MemoryPermission>(permissions));
}

bool VirtualMemorySpace::CanAllocateSubspaces() {
  return OS::CanReserveAddressSpace();
}

std::unique_ptr<v8::VirtualMemorySpace> VirtualMemorySpace::AllocateSubspace(
    Address hint, size_t size, size_t alignment,
    PagePermissions max_permissions) {
  DCHECK(IsAligned(alignment, AllocationGranularity()));
  DCHECK(IsAligned(hint, alignment));
  DCHECK(IsAligned(size, AllocationGranularity()));

  base::OS::AddressSpaceReservation reservation =
      OS::CreateAddressSpaceReservation(
          reinterpret_cast<void*>(hint), size, alignment,
          static_cast<base::OS::MemoryPermission>(max_permissions));
  if (!reservation) return nullptr;
  return std::unique_ptr<v8::VirtualMemorySpace>(
      new VirtualMemorySubspace(reservation, this));
}

bool VirtualMemorySpace::ReleasePages(Address address, size_t size,
                                      size_t new_size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));
  DCHECK(IsAligned(new_size, PageSize()));
  DCHECK_LT(new_size, size);

  return base::OS::Release(reinterpret_cast<void*>(address + new_size),
                           size - new_size);
}

bool VirtualMemorySpace::DiscardSystemPages(Address address, size_t size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return base::OS::DiscardSystemPages(reinterpret_cast<void*>(address), size);
}

bool VirtualMemorySpace::DecommitPages(Address address, size_t size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return base::OS::DecommitPages(reinterpret_cast<void*>(address), size);
}

// Sub-space implementation
VirtualMemorySubspace::VirtualMemorySubspace(
    OS::AddressSpaceReservation reservation, VirtualMemorySpace* parent_space)
    : reservation_(reservation),
      region_allocator_((reinterpret_cast<Address>(reservation.base())),
                        reservation.size(),
                        parent_space->AllocationGranularity()),
      parent_space_(parent_space) {
#if V8_OS_WIN
  // On Windows, the address space reservation needs to be split and merged at
  // the OS level as well.
  region_allocator_.set_on_split_callback([this](Address start, size_t size) {
    DCHECK(IsAligned(start, AllocationGranularity()));
    CHECK(OS::SplitAddressSpaceReservation(
        reservation_, reinterpret_cast<void*>(start), size));
  });
  region_allocator_.set_on_merge_callback([this](Address start, size_t size) {
    DCHECK(IsAligned(start, AllocationGranularity()));
    CHECK(OS::MergeAddressSpaceReservations(
        reservation_, reinterpret_cast<void*>(start), size));
  });
#endif
}

VirtualMemorySubspace::~VirtualMemorySubspace() {
  if (parent_space_->IsSubspace()) {
    // In this case, the parent must free the region allocated for us.
    static_cast<VirtualMemorySubspace*>(parent_space_)->FreeSubspace(this);
  }
  CHECK(OS::FreeAddressSpaceReservation(reservation_));
}

void VirtualMemorySubspace::SetRandomSeed(int64_t seed) {
  MutexGuard guard(&mutex_);
  rng_.SetSeed(seed);
}

Address VirtualMemorySubspace::GetRandomPageAddress() {
  MutexGuard guard(&mutex_);
  // TODO(v8) The random numbers generated here aren't uniformly distributed if
  // the size isn't a power of two.
  Address addr = GetBase() + (rng_.NextInt64() % GetSize());
  return RoundDown(addr, AllocationGranularity());
}

Address VirtualMemorySubspace::AllocatePages(Address hint, size_t size,
                                             size_t alignment,
                                             PagePermissions permissions) {
  DCHECK(IsAligned(alignment, AllocationGranularity()));
  DCHECK(IsAligned(hint, alignment));
  DCHECK(IsAligned(size, AllocationGranularity()));

  MutexGuard guard(&mutex_);

  Address address = region_allocator_.AllocateRegion(hint, size, alignment);
  if (address == RegionAllocator::kAllocationFailure) return kNullAddress;

  if (!OS::Allocate(reservation_, reinterpret_cast<void*>(address), size,
                    static_cast<base::OS::MemoryPermission>(permissions))) {
    // This most likely means that we ran out of memory.
    CHECK_EQ(size, region_allocator_.FreeRegion(address));
    return kNullAddress;
  }

  return address;
}

bool VirtualMemorySubspace::FreePages(Address address, size_t size) {
  DCHECK(IsAligned(address, AllocationGranularity()));
  DCHECK(IsAligned(size, AllocationGranularity()));

  MutexGuard guard(&mutex_);
  if (region_allocator_.CheckRegion(address) != size) return false;

  // The order here is important: on Windows, the allocation first has to be
  // freed to a placeholder before the placeholder can be merged (during the
  // merge_callback of the RegionAllocation) with any surrounding placeholder
  // mappings.
  CHECK(OS::Free(reservation_, reinterpret_cast<void*>(address), size));
  CHECK_EQ(size, region_allocator_.FreeRegion(address));
  return true;
}

bool VirtualMemorySubspace::SetPagePermissions(Address address, size_t size,
                                               PagePermissions permissions) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return OS::SetPermissions(
      reservation_, reinterpret_cast<void*>(address), size,
      static_cast<base::OS::MemoryPermission>(permissions));
}

std::unique_ptr<v8::VirtualMemorySpace> VirtualMemorySubspace::AllocateSubspace(
    Address hint, size_t size, size_t alignment,
    PagePermissions max_permissions) {
  DCHECK(IsAligned(alignment, AllocationGranularity()));
  DCHECK(IsAligned(hint, alignment));
  DCHECK(IsAligned(size, AllocationGranularity()));

  MutexGuard guard(&mutex_);

  Address address = region_allocator_.AllocateRegion(hint, size, alignment);
  if (address == RegionAllocator::kAllocationFailure) return nullptr;

  OS::AddressSpaceReservation reservation = OS::CreateAddressSpaceReservation(
      reservation_, reinterpret_cast<void*>(address), size,
      static_cast<base::OS::MemoryPermission>(max_permissions));
  if (!reservation) {
    CHECK_EQ(size, region_allocator_.FreeRegion(address));
    return nullptr;
  }
  return std::unique_ptr<v8::VirtualMemorySpace>(
      new VirtualMemorySubspace(reservation, this));
}

bool VirtualMemorySubspace::ReleasePages(Address address, size_t size,
                                         size_t new_size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));
  DCHECK(IsAligned(new_size, PageSize()));
  DCHECK_LT(new_size, size);

  return base::OS::Release(reservation_,
                           reinterpret_cast<void*>(address + new_size),
                           size - new_size);
}

bool VirtualMemorySubspace::DiscardSystemPages(Address address, size_t size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return base::OS::DiscardSystemPages(reservation_,
                                      reinterpret_cast<void*>(address), size);
}

bool VirtualMemorySubspace::DecommitPages(Address address, size_t size) {
  DCHECK(IsAligned(address, PageSize()));
  DCHECK(IsAligned(size, PageSize()));

  return base::OS::DecommitPages(reservation_, reinterpret_cast<void*>(address),
                                 size);
}

void VirtualMemorySubspace::FreeSubspace(VirtualMemorySubspace* subspace) {
  MutexGuard guard(&mutex_);

  size_t freed_size = region_allocator_.FreeRegion(subspace->GetBase());
  CHECK_EQ(freed_size, subspace->GetSize());
}

}  // namespace base
}  // namespace v8
