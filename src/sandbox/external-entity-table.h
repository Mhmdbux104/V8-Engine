// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_EXTERNAL_ENTITY_TABLE_H_
#define V8_SANDBOX_EXTERNAL_ENTITY_TABLE_H_

#include <set>
#include <vector>

#include "include/v8-platform.h"
#include "include/v8config.h"
#include "src/base/atomicops.h"
#include "src/base/memory.h"
#include "src/base/platform/mutex.h"
#include "src/common/globals.h"

#ifdef V8_COMPRESS_POINTERS

namespace v8 {
namespace internal {

class Isolate;

/**
 * A thread-safe table with a fixed maximum size for storing references to
 * objects located outside of the sandbox.
 *
 * An external entity table provides the basic mechanisms to ensure
 * safe access to objects located outside the sandbox, but referenced
 * from within it. When an external entity table is used, objects located
 * inside the sandbox reference outside objects through indices into the table.
 *
 * The ExternalEntityTable class should be seen an an incomplete class that
 * needs to be extended by a concrete implementation class, such as the
 * ExternalPointerTable class, as it is lacking some functionality. In
 * particular, while the ExternalEntityTable implements the reserving, growing,
 * and shrinking of the backing memory as well as entry allocation routines, it
 * does not implement any logic for reclaiming entries such as garbage
 * collection. This must be done by the child classes.
 */
template <typename Entry, size_t size>
class V8_EXPORT_PRIVATE ExternalEntityTable {
 protected:
  static constexpr int kEntrySize = sizeof(Entry);
  static constexpr size_t kReservationSize = size;
  static constexpr size_t kMaxCapacity = kReservationSize / kEntrySize;

  // Struct representing the head of the freelist of a table.
  //
  // An external entity table uses a simple, singly-linked list to manage free
  // entries. Each entry on the freelist contains the 32-bit index of the next
  // entry. The last entry points to zero.
  struct FreelistHead {
    constexpr FreelistHead() : next_(0), length_(0) {}
    constexpr FreelistHead(uint32_t next, uint32_t length)
        : next_(next), length_(length) {}

    // Returns the index of the next entry on the freelist.
    // If the freelist is empty, this returns zero.
    uint32_t next() const { return next_; }

    // Returns the total length of the freelist.
    uint32_t length() const { return length_; }

    bool is_empty() const {
      // It would be enough to just check that the size is zero. However, when
      // the size is zero, the next entry must also be zero, and checking that
      // both values are zero allows the compiler to insert a single 64-bit
      // comparison against zero.
      DCHECK_EQ(next_ == 0, length_ == 0);
      return next_ == 0 && length_ == 0;
    }

   private:
    uint32_t next_;
    uint32_t length_;
  };

  // We expect the FreelistHead struct to fit into a single atomic word.
  // Otherwise, access to it would be slow.
  static_assert(std::atomic<FreelistHead>::is_always_lock_free);

  // A group of related segments in an external entity table.
  //
  // A space represents a group of segments that share the same freelist. As
  // such, they are the "unit" of entry memory management in a table. Spaces
  // allow implementing such things as:
  // * Young generation GC support (a separate space is used for the young
  // generation)
  // * Having double-width entries in a table (a dedicated space contains only
  // double-width entries)
  // * Sharing one table between multiple isolates that perform GC independently
  // (each Isolate owns one space)
  struct Space {
   public:
    Space() = default;
    Space(const Space&) = delete;
    Space& operator=(const Space&) = delete;

    // Determines the number of entries currently on the freelist.
    // As table entries can be allocated from other threads, the freelist size
    // may have changed by the time this method returns. As such, the returned
    // value should only be treated as an approximation.
    uint32_t freelist_length() const;

    uint32_t num_segments();
    bool is_empty() { return num_segments() == 0; }

    // The capacity of a space is the total number of entries it can contain.
    uint32_t capacity() { return num_segments() * kEntriesPerSegment; }

    const std::set<uint32_t>& segments() const { return segments_; }

    static uint32_t SegmentForEntry(uint32_t index) {
      return index / kEntriesPerSegment;
    }

    // Returns true if this space contains the entry with the given index.
    bool Contains(uint32_t index) {
      uint32_t segment = SegmentForEntry(index);
      // TODO binary search or std::set?
      return segments_.contains(segment);
    }

   protected:
    friend class ExternalEntityTable<Entry, size>;

    // The freelist used by this space.
    // This contains both the index of the first entry in the freelist and the
    // total length of the freelist as both values need to be updated together
    // in a single atomic operation to stay consistent in the case of concurrent
    // entry allocations.
    std::atomic<FreelistHead> freelist_head_ = FreelistHead();

    // The list of segments belonging to this space.
    // This is protected by the same lock that protects the table segment
    // allocation.
    std::set<uint32_t> segments_;

    // Mutex guarding segment allocation and removal for this space.
    base::Mutex mutex_;
  };

  ExternalEntityTable() = default;
  ExternalEntityTable(const ExternalEntityTable&) = delete;
  ExternalEntityTable& operator=(const ExternalEntityTable&) = delete;

  // Access the entry at the specified index.
  // The index must be less than the current capacity.
  Entry& at(uint32_t index);
  const Entry& at(uint32_t index) const;

  // Returns true if this table has been initialized.
  bool is_initialized() const;

  // Returns the current capacity of the table, expressed as number of entries.
  //
  // The capacity of the table may increase during entry allocation (if the
  // table is grown) and may decrease during sweeping (if segments at the end
  // are free). As the former may happen concurrently, the capacity can only be
  // used reliably if either the table mutex is held or if all mutator threads
  // are currently stopped. However, it is fine to use this value to
  // sanity-check incoming ExternalPointerHandles in debug builds (there's no
  // need for actual bounds-checks because out-of-bounds accesses are guaranteed
  // to result in a harmless crash).
  uint32_t capacity() const;

  // Initializes the table by reserving the backing memory, allocating an
  // initial segment, and populating the freelist.
  void InitializeTable();

  // Deallocates all memory associated with this table.
  void TearDownTable();

  // Allocates a new entry and return its index.
  //
  // If there are no free entries, then this will grow the table.
  // This method is atomic and can be called from background threads.
  uint32_t AllocateEntry(Space* space);

  // Attempts to allocate an entry below the specified index.
  //
  // If there are no free entries at a lower index, this method will fail and
  // return zero. The threshold index must be at or below the current capacity.
  // This method will therefore never grow the table.
  // This method is atomic and can be called from background threads.
  uint32_t AllocateEntryBelow(Space* space, uint32_t threshold_index);

  // Try to allocate the first entry of the freelist.
  //
  // This method is mostly a wrapper around an atomic compare-and-swap which
  // replaces the current freelist head with the next entry in the freelist,
  // thereby allocating the entry at the start of the freelist.
  bool TryAllocateEntryFromFreelist(Space* space, FreelistHead freelist);

  // private:

  FreelistHead Extend(Space* space);

  uint32_t AllocateTableSegment();

  void FreeTableSegment(uint32_t segment_id);

  // Marker value for the freelist_head_ member to indicate that entry
  // allocation is currently forbidden, for example because the table is being
  // swept as part of a mark+sweep garbage collection. This value should never
  // occur as freelist_head_ value during normal operations and should be easy
  // to recognize.
  static constexpr FreelistHead kEntryAllocationIsForbiddenMarker =
      FreelistHead(-1, -1);

  // For managing the table's backing memory, the table is divided into
  // segments of this size.
  static constexpr size_t kSegmentSize = 64 * KB;

  static constexpr size_t kEntriesPerSegment = kSegmentSize / kEntrySize;

  inline uint32_t first_index_in(uint32_t segment) const {
    return segment * kEntriesPerSegment;
  }

  inline uint32_t last_index_in(uint32_t segment) const {
    return first_index_in(segment) + kEntriesPerSegment - 1;
  }

  // The pointer to the base of the virtual address space backing this table.
  // All entry accesses happen through this pointer.
  // It is equivalent to |vas_->base()| and is effectively const after
  // initialization since the backing memory is never reallocated.
  Entry* base_ = nullptr;

  // The virtual address space backing this table.
  // This is used to manage the underlying OS pages, in particular to allocate
  // and free the segments that make up the table.
  std::unique_ptr<VirtualAddressSpace> vas_ = nullptr;
  // The size and layout of this class must be deterministic.
  static_assert(sizeof(std::unique_ptr<VirtualAddressSpace>) ==
                kSystemPointerSize);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS

#endif  // V8_SANDBOX_EXTERNAL_ENTITY_TABLE_H_
