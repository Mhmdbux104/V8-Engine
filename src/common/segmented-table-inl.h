// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_SEGMENTED_TABLE_INL_H_
#define V8_COMMON_SEGMENTED_TABLE_INL_H_

#include "src/base/emulated-virtual-address-subspace.h"
#include "src/common/assert-scope.h"
#include "src/common/segmented-table.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

#ifdef V8_TARGET_ARCH_64_BIT

template <typename Entry, size_t size>
Address SegmentedTable<Entry, size>::base() const {
  DCHECK(is_initialized());
  return reinterpret_cast<Address>(base_);
}

#endif

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Segment::Segment(Handle first_entry)
    : first_entry_(first_entry) {
  if constexpr (kUseContiguousMemory) {
    DCHECK(first_entry % kEntriesPerSegment == 0);
  }
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::Segment
SegmentedTable<Entry, size>::Segment::Containing(Handle handle) {
  if constexpr (kUseContiguousMemory) {
    constexpr size_t kSegmentMask = ~(kEntriesPerSegment - 1);
    return Segment(handle & kSegmentMask);
  } else {
    constexpr size_t kSegmentMask = ~(kSegmentSize - 1);
    return Segment(reinterpret_cast<Handle>(reinterpret_cast<Address>(handle) &
                                            kSegmentMask));
  }
}

template <typename Entry, size_t size>
Entry& SegmentedTable<Entry, size>::at(Handle handle) {
#ifdef V8_TARGET_ARCH_64_BIT
  return base_[handle];
#else
  return *reinterpret_cast<Entry*>(handle);
#endif
}

template <typename Entry, size_t size>
const Entry& SegmentedTable<Entry, size>::at(Handle handle) const {
#ifdef V8_TARGET_ARCH_64_BIT
  return base_[handle];
#else
  return *reinterpret_cast<Entry*>(handle);
#endif
}

template <typename Entry, size_t size>
bool SegmentedTable<Entry, size>::is_initialized() const {
#ifdef V8_TARGET_ARCH_64_BIT
  DCHECK(!base_ || reinterpret_cast<Address>(base_) == vas_->base());
  return base_ != nullptr;
#else
  return true;
#endif
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::Initialize() {
#ifdef V8_TARGET_ARCH_64_BIT

  DCHECK(!is_initialized());
  DCHECK_EQ(vas_, nullptr);

  VirtualAddressSpace* root_space = GetPlatformVirtualAddressSpace();
  DCHECK(IsAligned(kReservationSize, root_space->allocation_granularity()));

  if (root_space->CanAllocateSubspaces()) {
    auto subspace = root_space->AllocateSubspace(VirtualAddressSpace::kNoHint,
                                                 kReservationSize, kSegmentSize,
                                                 PagePermissions::kReadWrite);
    vas_ = subspace.release();
  } else {
    // This may be required on old Windows versions that don't support
    // VirtualAlloc2, which is required for subspaces. In that case, just use a
    // fully-backed emulated subspace.
    Address reservation_base = root_space->AllocatePages(
        VirtualAddressSpace::kNoHint, kReservationSize, kSegmentSize,
        PagePermissions::kNoAccess);
    if (reservation_base) {
      vas_ = new base::EmulatedVirtualAddressSubspace(
          root_space, reservation_base, kReservationSize, kReservationSize);
    }
  }
  if (!vas_) {
    V8::FatalProcessOutOfMemory(
        nullptr, "SegmentedTable::InitializeTable (subspace allocation)");
  }
  base_ = reinterpret_cast<Entry*>(vas_->base());

  if constexpr (kIsWriteProtected) {
    CHECK(ThreadIsolation::WriteProtectMemory(
        base(), size, PageAllocator::Permission::kNoAccess));
  }
#endif
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::TearDown() {
#ifdef V8_TARGET_ARCH_64_BIT
  DCHECK(is_initialized());

  base_ = nullptr;
  delete vas_;
  vas_ = nullptr;
#endif
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::FreelistHead
SegmentedTable<Entry, size>::InitializeFreeList(Segment segment,
                                                uint32_t start_offset) {
  DCHECK_LT(start_offset, kEntriesPerSegment);
  uint32_t num_entries = kEntriesPerSegment - start_offset;

  Handle first = segment.first_entry() + start_offset;
  Handle last = segment.last_entry();
  {
    WriteScope write_scope("Initialize segment freelist");
    for (Handle handle = first; handle != last; handle++) {
      at(handle).MakeFreelistEntry(handle + 1);
    }
    at(last).MakeFreelistEntry(0);
  }

  return FreelistHead(first, num_entries);
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Handle
SegmentedTable<Entry, size>::AddressToHandle(Address addr) const {
#ifdef V8_TARGET_ARCH_64_BIT
  uint32_t offset = static_cast<uint32_t>((addr - vas_->base()));
  return offset / sizeof(Entry);
#else
  return reinterpret_cast<Handle>(addr);
#endif
}

template <typename Entry, size_t size>
std::pair<typename SegmentedTable<Entry, size>::Segment,
          typename SegmentedTable<Entry, size>::FreelistHead>
SegmentedTable<Entry, size>::AllocateAndInitializeSegment() {
#ifdef V8_TARGET_ARCH_64_BIT
  Address start =
      vas_->AllocatePages(VirtualAddressSpace::kNoHint, kSegmentSize,
                          kSegmentSize, PagePermissions::kReadWrite);
  if (!start) {
    V8::FatalProcessOutOfMemory(nullptr, "SegmentedTable::AllocateSegment");
  }
#else
  PageAllocator* page_allocator = GetPlatformPageAllocator();
  void* allocation =
      page_allocator->AllocatePages(nullptr, kSegmentSize, kSegmentSize,
                                    PageAllocator::Permission::kReadWrite);
  if (!allocation) {
    V8::FatalProcessOutOfMemory(nullptr, "SegmentedTable::AllocateSegment");
  }
  Address start = reinterpret_cast<Address>(allocation);
#endif

  Handle first_entry = AddressToHandle(start);
  Segment segment = Segment::Containing(first_entry);

  FreelistHead freelist = InitializeFreeList(segment);

  return {segment, freelist};
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::FreeTableSegment(Segment segment) {
  Address segment_start = reinterpret_cast<Address>(&at(segment.first_entry()));
#ifdef V8_TARGET_ARCH_64_BIT
  vas_->FreePages(segment_start, kSegmentSize);
#else
  GetPlatformPageAllocator()->FreePages(reinterpret_cast<void*>(segment_start),
                                        kSegmentSize);
#endif
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_SEGMENTED_TABLE_INL_H_
