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

#ifdef TMP_DEFINE_USE_INDICES

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::Segment
SegmentedTable<Entry, size>::Segment::At(uint32_t offset) {
  DCHECK(IsAligned(offset, kSegmentSize));
  uint32_t number = offset / kSegmentSize;
  return Segment(number * kEntriesPerSegment);
}

#endif

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Segment::Segment(Handle first_entry)
    : first_entry_(first_entry) {
#ifdef TMP_DEFINE_USE_INDICES
  DCHECK(first_entry % kEntriesPerSegment == 0);
#endif
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::Segment
SegmentedTable<Entry, size>::Segment::Containing(Handle handle) {
#ifdef TMP_DEFINE_USE_INDICES
  constexpr size_t kSegmentMask = ~(kEntriesPerSegment - 1);
  return Segment(handle & kSegmentMask);
#else
  constexpr size_t kSegmentMask = ~(kSegmentSize - 1);
  return Segment(reinterpret_cast<Handle>(reinterpret_cast<Address>(handle) &
                                          kSegmentMask));
#endif
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Space::~Space() {
  // The segments belonging to this space must have already been deallocated
  // (through TearDownSpace()), otherwise we may leak memory.
  DCHECK(segments_.empty());
}

template <typename Entry, size_t size>
uint32_t SegmentedTable<Entry, size>::Space::freelist_length() const {
  auto freelist = freelist_head_.load(std::memory_order_relaxed);
  return freelist.length();
}

template <typename Entry, size_t size>
uint32_t SegmentedTable<Entry, size>::Space::num_segments() {
  mutex_.AssertHeld();
  return static_cast<uint32_t>(segments_.size());
}

template <typename Entry, size_t size>
bool SegmentedTable<Entry, size>::Space::Contains(Handle index) {
  base::MutexGuard guard(&mutex_);
  Segment segment = Segment::Containing(index);
  return segments_.find(segment) != segments_.end();
}

template <typename Entry, size_t size>
Entry& SegmentedTable<Entry, size>::at(Handle handle) {
#ifdef TMP_DEFINE_USE_INDICES
  return base_[handle];
#else
  return *reinterpret_cast<Entry*>(handle);
#endif
}

template <typename Entry, size_t size>
const Entry& SegmentedTable<Entry, size>::at(Handle handle) const {
#ifdef TMP_DEFINE_USE_INDICES
  return base_[handle];
#else
  return *reinterpret_cast<Entry*>(handle);
#endif
}

template <typename Entry, size_t size>
bool SegmentedTable<Entry, size>::is_initialized() const {
#ifdef TMP_DEFINE_USE_INDICES
  DCHECK(!base_ || reinterpret_cast<Address>(base_) == vas_->base());
  return base_ != nullptr;
#else
  return true;
#endif
}

#ifdef TMP_DEFINE_USE_INDICES

template <typename Entry, size_t size>
Address SegmentedTable<Entry, size>::base() const {
  DCHECK(is_initialized());
  return reinterpret_cast<Address>(base_);
}

#endif

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::Initialize() {
#ifdef TMP_DEFINE_USE_INDICES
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
#endif
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::TearDown() {
#ifdef TMP_DEFINE_USE_INDICES
  DCHECK(is_initialized());

  base_ = nullptr;
  delete vas_;
  vas_ = nullptr;
#endif
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::InitializeSpace(Space* space) {
#ifdef DEBUG
  DCHECK_EQ(space->owning_table_, nullptr);
  space->owning_table_ = this;
#endif
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::TearDownSpace(Space* space) {
  DCHECK(is_initialized());
  DCHECK(space->BelongsTo(this));
  for (auto segment : space->segments_) {
    FreeTableSegment(segment);
  }
  space->segments_.clear();
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Handle SegmentedTable<Entry, size>::AllocateEntry(
    Space* space) {
  DCHECK(is_initialized());
  DCHECK(space->BelongsTo(this));

  // We currently don't want entry allocation to trigger garbage collection as
  // this may cause seemingly harmless pointer field assignments to trigger
  // garbage collection. This is especially true for lazily-initialized
  // external pointer slots which will typically only allocate the external
  // pointer table entry when the pointer is first set to a non-null value.
  DisallowGarbageCollection no_gc;

  while (true) {
    FreelistHead freelist =
        space->freelist_head_.load(std::memory_order_acquire);
    if (!freelist.is_empty()) {
      // If the freelist is not empty, try to allocate from it.
      if (!TryAllocateEntryFromFreelist(space, freelist)) {
        // Something changed, retry.
        continue;
      }
      Handle allocated_entry = freelist.next();
      DCHECK(space->Contains(allocated_entry));
      return allocated_entry;
    } else {
      // This is essentially DCLP (see
      // https://preshing.com/20130930/double-checked-locking-is-fixed-in-cpp11/)
      // and so requires an acquire load as well as a release store in
      // Grow() to prevent reordering of memory accesses, which could for
      // example cause one thread to read a freelist entry before it has
      // been properly initialized.

      // Freelist is empty. Need to take the lock, then attempt to allocate a
      // new segment if no other thread has done it in the meantime.
      base::MutexGuard guard(&space->mutex_);

      // Reload freelist head in case another thread already grew the table.
      freelist = space->freelist_head_.load(std::memory_order_relaxed);

      if (!freelist.is_empty()) {
        // Something changed, retry.
        continue;
      }

      // Freelist is (still) empty so extend this space by another segment.
      auto [segment, freelist] = AllocateTableSegment();

      // Take out the first entry before we link it to the freelist_head.
      Handle allocated_entry = AllocateEntryFromFreelistNonAtomic(&freelist);

      // Add the segment to the map and link the new freelist.
      space->segments_.insert(segment);
      LinkFreelist(&space->freelist_head_, freelist, segment.last_entry());
      return allocated_entry;
    }
  }
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Handle
SegmentedTable<Entry, size>::AllocateEntryBelow(Space* space,
                                                Handle threshold_index) {
  DCHECK(is_initialized());

  FreelistHead freelist;
  bool success = false;
  while (!success) {
    freelist = space->freelist_head_.load(std::memory_order_acquire);
    // Check that the next free entry is below the threshold.
    if (freelist.is_empty() || freelist.next() >= threshold_index) return 0;

    success = TryAllocateEntryFromFreelist(space, freelist);
  }

  Handle allocated_entry = freelist.next();
  DCHECK(space->Contains(allocated_entry));
  DCHECK_NE(allocated_entry, 0);
  DCHECK_LT(allocated_entry, threshold_index);
  return allocated_entry;
}

template <typename Entry, size_t size>
bool SegmentedTable<Entry, size>::TryAllocateEntryFromFreelist(
    Space* space, FreelistHead freelist) {
  DCHECK(!freelist.is_empty());
  DCHECK(space->Contains(freelist.next()));

  Entry& freelist_entry = at(freelist.next());
  // TODO(sroettger): this access doesn't support concurrent unmap. We could
  // temporarily swap the freelist head with an empty list before reading the
  // next pointer.
  Handle next_freelist_entry = freelist_entry.GetNextFreelistEntryIndex();
  FreelistHead new_freelist(next_freelist_entry, freelist.length() - 1);
  if (!space->freelist_head_.compare_exchange_strong(
          freelist, new_freelist, std::memory_order_relaxed)) {
    return false;
  }

  // When the CAS succeeded, the entry must've been a freelist entry.
  // Otherwise, this is not guaranteed as another thread may have allocated
  // and overwritten the same entry in the meantime.
  DCHECK_IMPLIES(freelist.length() > 1, !new_freelist.is_empty());
  DCHECK_IMPLIES(freelist.length() == 1, new_freelist.is_empty());
  return true;
}

template <typename Entry, size_t size>
SegmentedTable<Entry, size>::Handle
SegmentedTable<Entry, size>::AllocateEntryFromFreelistNonAtomic(
    FreelistHead* freelist_head) {
  DCHECK(!freelist_head->is_empty());
  Handle handle = freelist_head->next();
  Handle next_next = at(freelist_head->next()).GetNextFreelistEntryIndex();
  *freelist_head = FreelistHead(next_next, freelist_head->length() - 1);
  return handle;
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::FreeEntry(
    std::atomic<FreelistHead>* freelist_head, Handle entry) {
  LinkFreelist(freelist_head, FreelistHead(entry, 1), entry);
}

template <typename Entry, size_t size>
typename SegmentedTable<Entry, size>::FreelistHead
SegmentedTable<Entry, size>::LinkFreelist(
    std::atomic<FreelistHead>* freelist_head, FreelistHead freelist_to_link,
    Handle last_element) {
  FreelistHead current_head, new_head;
  do {
    current_head = freelist_head->load();
    new_head = FreelistHead(freelist_to_link.next(),
                            freelist_to_link.length() + current_head.length());
    {
      std::conditional_t<IsWriteProtected, CFIMetadataWriteScope,
                         NopRwxMemoryWriteScope>
          write_scope("write free list entry");
      at(last_element).MakeFreelistEntry(current_head.next());
    }
    // This must be a release store to prevent reordering of the preceeding
    // stores to the freelist from being reordered past this store. See
    // AllocateEntry() for more details.
  } while (!freelist_head->compare_exchange_strong(current_head, new_head,
                                                   std::memory_order_release));

  return new_head;
}

template <typename Entry, size_t size>
std::pair<typename SegmentedTable<Entry, size>::Segment,
          typename SegmentedTable<Entry, size>::FreelistHead>
SegmentedTable<Entry, size>::AllocateTableSegment() {
#ifdef TMP_DEFINE_USE_INDICES
  Address start =
      vas_->AllocatePages(VirtualAddressSpace::kNoHint, kSegmentSize,
                          kSegmentSize, PagePermissions::kReadWrite);
  if (!start) {
    V8::FatalProcessOutOfMemory(nullptr, "SegmentedTable::AllocateSegment");
  }
  uint32_t offset = static_cast<uint32_t>((start - vas_->base()));
  Segment segment = Segment::At(offset);
#else
  PageAllocator* page_allocator = GetPlatformPageAllocator();
  void* allocation =
      page_allocator->AllocatePages(nullptr, kSegmentSize, kSegmentSize,
                                    PageAllocator::Permission::kReadWrite);
  if (!allocation) {
    V8::FatalProcessOutOfMemory(nullptr, "SegmentedTable::AllocateSegment");
  }
  Segment segment = Segment::Containing(reinterpret_cast<Handle>(allocation));
#endif

  Handle first = segment.first_entry();
  Handle last = segment.last_entry();
  {
    WriteScope write_scope("Initialize segment freelist");
    for (Handle handle = first; handle != last; handle++) {
      at(handle).MakeFreelistEntry(handle + 1);
    }
    at(last).MakeFreelistEntry(0);
  }

  return {segment, FreelistHead(first, kEntriesPerSegment)};
}

template <typename Entry, size_t size>
void SegmentedTable<Entry, size>::FreeTableSegment(Segment segment) {
#ifdef TMP_DEFINE_USE_INDICES
  Address segment_start = vas_->base() + segment.offset();
  vas_->FreePages(segment_start, kSegmentSize);
#else
  PageAllocator* page_allocator = GetPlatformPageAllocator();
  page_allocator->FreePages(reinterpret_cast<void*>(segment.first_entry()),
                            kSegmentSize);
#endif
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_SEGMENTED_TABLE_INL_H_
