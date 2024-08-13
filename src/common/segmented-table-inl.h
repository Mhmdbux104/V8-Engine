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

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::Segment
SegmentedTable<Entry, size>::Segment::At(uint32_t offset) {
  DCHECK(IsAligned(offset, kSegmentSize));
  uint32_t number = offset / kSegmentSize;
  return Segment(number);
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::Segment
SegmentedTable<Entry, size>::Segment::Containing(uint32_t entry_index) {
  uint32_t number = entry_index / kEntriesPerSegment;
  return Segment(number);
}

template <typename Entry, size_t size>
Entry& SegmentedTable<Entry, size>::at(uint32_t index) {
  return base_[index];
}

template <typename Entry, size_t size>
const Entry& SegmentedTable<Entry, size>::at(uint32_t index) const {
  return base_[index];
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::WriteIterator
SegmentedTable<Entry, size>::iter_at(uint32_t index) {
  return WriteIterator(base_, index);
}

template <typename Entry, size_t size>
bool SegmentedTable<Entry, size>::is_initialized() const {
  DCHECK(!base_ || reinterpret_cast<Address>(base_) == vas_->base());
  return base_ != nullptr;
}

template <typename Entry, size_t size>
Address SegmentedTable<Entry, size>::base() const {
  DCHECK(is_initialized());
  return reinterpret_cast<Address>(base_);
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::Initialize() {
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
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::TearDown() {
  DCHECK(is_initialized());

  base_ = nullptr;
  delete vas_;
  vas_ = nullptr;
}

template <typename Entry, size_t size>
std::pair<typename SegmentedTable<Entry, size>::Segment,
          typename SegmentedTable<Entry, size>::FreelistHead>
SegmentedTable<Entry, size>::AllocateTableSegment() {
  Address start =
      vas_->AllocatePages(VirtualAddressSpace::kNoHint, kSegmentSize,
                          kSegmentSize, PagePermissions::kReadWrite);
  if (!start) {
    V8::FatalProcessOutOfMemory(nullptr, "SegmentedTable::AllocateSegment");
  }
  uint32_t offset = static_cast<uint32_t>((start - vas_->base()));
  Segment segment = Segment::At(offset);

  uint32_t first = segment.first_entry();
  uint32_t last = segment.last_entry();
  {
    WriteIterator it = iter_at(first);
    while (it.index() != last) {
      it->MakeFreelistEntry(it.index() + 1);
      ++it;
    }
    it->MakeFreelistEntry(0);
  }

  return {segment, FreelistHead(first, kEntriesPerSegment)};
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::FreeTableSegment(Segment segment) {
  Address segment_start = vas_->base() + segment.offset();
  vas_->FreePages(segment_start, kSegmentSize);
}

template <typename Entry, size_t size>
uint32_t FooSegmentedTable<Entry, size>::AllocateEntry() {
  DCHECK(this->is_initialized());

  while (true) {
    FreelistHead freelist = freelist_head_.load(std::memory_order_acquire);
    if (!freelist.is_empty()) {
      // If the freelist is not empty, try to allocate from it.
      if (!TryAllocateEntry()) {
        // Something changed, retry.
        continue;
      }
      uint32_t allocated_entry = freelist.next();
      return allocated_entry;
    } else {
      // This is essentially DCLP (see
      // https://preshing.com/20130930/double-checked-locking-is-fixed-in-cpp11/)
      // and so requires an acquire load as well as a release store in
      // AllocateTableSegment() to prevent reordering of memory accesses, which
      // could for example cause one thread to read a freelist entry before it
      // has been properly initialized.

      // Freelist is empty. Need to take the lock, then attempt to allocate a
      // new segment if no other thread has done it in the meantime.
      base::MutexGuard guard(&allocation_mutex_);

      // Reload freelist head in case another thread already grew the table.
      freelist = freelist_head_.load(std::memory_order_relaxed);

      if (!freelist.is_empty()) {
        // Something changed, retry.
        continue;
      }

      // Freelist is (still) empty so extend this space by another segment.
      auto [segment, freelist] = this->AllocateTableSegment();

      // Take out the first entry before we link it to the freelist_head.
      uint32_t allocated_entry = AllocateEntryFromFreelistNonAtomic(&freelist);

      LinkFreelist(freelist, segment.last_entry());
      return allocated_entry;
    }
  }
}

template <typename Entry, size_t size>
bool FooSegmentedTable<Entry, size>::TryAllocateEntry() {
  FreelistHead current_freelist_head = freelist_head_.load();
  Entry& freelist_entry = this->at(current_freelist_head.next());
  // TODO(sroettger): this access doesn't support concurrent unmap. We could
  // temporarily swap the freelist head with an empty list before reading the
  // next pointer.
  uint32_t next_freelist_entry = freelist_entry.GetNextFreelistEntryIndex();
  FreelistHead new_freelist_head(next_freelist_entry,
                                 current_freelist_head.length() - 1);
  if (!freelist_head_.compare_exchange_strong(current_freelist_head,
                                              new_freelist_head,
                                              std::memory_order_relaxed)) {
    return false;
  }

  // When the CAS succeeded, the entry must've been a freelist entry.
  // Otherwise, this is not guaranteed as another thread may have allocated
  // and overwritten the same entry in the meantime.
  DCHECK_IMPLIES(current_freelist_head.length() > 1,
                 !new_freelist_head.is_empty());
  DCHECK_IMPLIES(current_freelist_head.length() == 1,
                 new_freelist_head.is_empty());

  return true;
}

template <typename Entry, size_t size>
uint32_t FooSegmentedTable<Entry, size>::AllocateEntryFromFreelistNonAtomic(
    FreelistHead* freelist_head) {
  DCHECK(!freelist_head->is_empty());
  uint32_t handle = freelist_head->next();
  uint32_t next_next =
      this->at(freelist_head->next()).GetNextFreelistEntryIndex();
  *freelist_head = FreelistHead(next_next, freelist_head->length() - 1);
  return handle;
}

template <typename Entry, size_t size>
void FooSegmentedTable<Entry, size>::FreeEntry(uint32_t entry) {
  LinkFreelist(FreelistHead(entry, 1), entry);
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::FreelistHead
FooSegmentedTable<Entry, size>::LinkFreelist(FreelistHead freelist_to_link,
                                             uint32_t last_element) {
  FreelistHead current_head, new_head;
  do {
    current_head = freelist_head_.load();
    new_head = FreelistHead(freelist_to_link.next(),
                            freelist_to_link.length() + current_head.length());
    {
      std::conditional_t<IsWriteProtected, CFIMetadataWriteScope,
                         NopRwxMemoryWriteScope>
          write_scope("write free list entry");
      this->at(last_element).MakeFreelistEntry(current_head.next());
    }
    // This must be a release store since we previously wrote the freelist
    // entries in AllocateTableSegment() and we need to prevent the writes from
    // being reordered past this store. See AllocateEntry() for more details.
  } while (!freelist_head_.compare_exchange_strong(current_head, new_head,
                                                   std::memory_order_release));

  return new_head;
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::WriteIterator::WriteIterator(Entry* base,
                                                          uint32_t index)
    : base_(base), index_(index), write_scope_("pointer table write") {}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_SEGMENTED_TABLE_INL_H_
