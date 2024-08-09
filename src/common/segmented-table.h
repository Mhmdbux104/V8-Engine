// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_SEGMENTED_TABLE_H_
#define V8_COMMON_SEGMENTED_TABLE_H_

#include <set>

#include "include/v8-internal.h"
#include "src/base/macros.h"
#include "src/common/code-memory-access.h"

namespace v8 {
namespace internal {

#ifdef V8_TARGET_ARCH_64_BIT
#define TMP_DEFINE_USE_INDICES
#endif

/**
 * A thread-safe table with a fixed maximum size split into segments.
 *
 * The table provides thread-safe allocation and free of segments and entries.
 * Free entries are tracked in an inline freelist.
 *
 * For the purpose of memory management, the table is partitioned into Segments
 * (for example 64kb memory chunks) that are grouped together in "Spaces". All
 * segments in a space share a freelist, and so entry allocation and garbage
 * collection happen on the level of spaces.
 *
 * The Entry type defines how the freelist is represented. For that, it must
 * implement the following methods:
 * - void MakeFreelistEntry(uint32_t next_entry_index)
 * - uint32_t GetNextFreelistEntry()
 */
template <typename Entry, size_t size>
class V8_EXPORT_PRIVATE SegmentedTable {
 public:
#ifdef TMP_DEFINE_USE_INDICES
  using Handle = uint32_t;
  Address HandleToAddress(Handle handle) {
    return reinterpret_cast<Address>(base_[handle]);
  }
#else
  // TODO Address vs Entry*?
  // doing math with the handle changes
  using Handle = Entry*;
  Address HandleToAddress(Handle handle) {
    return reinterpret_cast<Address>(handle);
  }
#endif

 protected:
  static constexpr bool IsWriteProtected = Entry::IsWriteProtected;
  using WriteScope = std::conditional_t<IsWriteProtected, CFIMetadataWriteScope,
                                        NopRwxMemoryWriteScope>;
  static constexpr int kEntrySize = sizeof(Entry);
  static constexpr size_t kReservationSize = size;
  static constexpr size_t kMaxCapacity = kReservationSize / kEntrySize;

  // For managing the table's backing memory, the table is partitioned into
  // segments of this size. Segments can then be allocated and freed using the
  // AllocateTableSegment() and FreeTableSegment() routines.
  static constexpr size_t kSegmentSize = 64 * KB;
  static constexpr size_t kEntriesPerSegment = kSegmentSize / kEntrySize;

  // Struct representing a segment of the table.
  struct Segment {
   public:
    // Returns the segment containing the entry at the given index.
    static Segment Containing(Handle entry_index);

#ifdef TMP_DEFINE_USE_INDICES
    // Returns the segment starting at the specified offset from the base of the
    // table.
    static Segment At(uint32_t offset);

    // The segments of a table are numbered sequentially. This method returns
    // the number of this segment.
    uint32_t number() const { return first_entry_ / kEntriesPerSegment; }

    // Returns the offset of this segment from the table base.
    Handle offset() const { return number() * kSegmentSize; }
#endif

    // Returns the index of the first entry in this segment.
    Handle first_entry() const { return first_entry_; }

    // Return the index of the last entry in this segment.
    Handle last_entry() const { return first_entry() + kEntriesPerSegment - 1; }

    // Segments are ordered by their id/offset.
    bool operator<(const Segment& other) const {
      return first_entry_ < other.first_entry_;
    }

   private:
    // Initialize a segment given its number.
    explicit Segment(Handle first_entry);

    // A segment is identified by the handle to the first entry. On 64 bit, this
    // is its offset from the base of the table.
    const Handle first_entry_;
  };

  // Struct representing the head of the freelist.
  //
  // An segmented table uses simple, singly-linked lists to manage free entries.
  // Each entry on the freelist contains the 32-bit index of the next entry. The
  // last entry points to zero.
  struct FreelistHead {
    constexpr FreelistHead() : next_(0), length_(0) {}
    constexpr FreelistHead(Handle next, uint32_t length)
        : next_(next), length_(length) {}

    // Returns the index of the next entry on the freelist.
    // If the freelist is empty, this returns zero.
    Handle next() const { return next_; }

    // Returns the total length of the freelist.
    uint32_t length() const { return length_; }

    bool is_empty() const { return length_ == 0; }

   private:
    Handle next_;
    uint32_t length_;
  };

  // We expect the FreelistHead struct to fit into a single atomic word.
  // Otherwise, access to it would be slow.
  static_assert(std::atomic<FreelistHead>::is_always_lock_free);

  // A collection of segments in a segmented table.
  //
  // For the purpose of memory management, a table is partitioned into segments
  // of a fixed size (e.g. 64kb). A Space is a collection of segments that all
  // share the same freelist. As such, entry allocation and freeing (e.g.
  // through garbage collection) all happen on the level of spaces.
  //
  // Spaces allow implementing features such as:
  // * Young generation GC support (a separate space is used for all entries
  //   belonging to the young generation)
  // * Having double-width entries in a table (a dedicated space is used that
  //   contains only double-width entries)
  // * Sharing one table between multiple isolates that perform GC independently
  //   (each Isolate owns one space)
  struct Space {
   public:
    Space() = default;
    Space(const Space&) = delete;
    Space& operator=(const Space&) = delete;
    ~Space();

    // Determines the number of entries currently on the freelist.
    // As entries can be allocated from other threads, the freelist size may
    // have changed by the time this method returns. As such, the returned
    // value should only be treated as an approximation.
    uint32_t freelist_length() const;

    // Returns the current number of segments currently associated with this
    // space.
    // The caller must lock the mutex.
    uint32_t num_segments();

    // Returns whether this space is currently empty.
    // The caller must lock the mutex.
    bool is_empty() { return num_segments() == 0; }

    // Returns the current capacity of this space.
    // The capacity of a space is the total number of entries it can contain.
    // The caller must lock the mutex.
    uint32_t capacity() { return num_segments() * kEntriesPerSegment; }

    // Returns true if this space contains the entry with the given index.
    bool Contains(Handle index);

#ifdef DEBUG
    // Check whether this space belongs to the given table.
    bool BelongsTo(const void* table) const { return owning_table_ == table; }
#endif  // DEBUG

   protected:
    friend class SegmentedTable<Entry, size>;

#ifdef DEBUG
    // In debug builds we keep track of which table a space belongs to to be
    // able to insert additional DCHECKs that verify that spaces are always used
    // with the correct table.
    std::atomic<void*> owning_table_ = nullptr;
#endif

    // The freelist used by this space.
    // This contains both the index of the first entry in the freelist and the
    // total length of the freelist as both values need to be updated together
    // in a single atomic operation to stay consistent in the case of concurrent
    // entry allocations.
    std::atomic<FreelistHead> freelist_head_ = FreelistHead();

    // The collection of segments belonging to this space.
    std::set<Segment> segments_;

    // Mutex guarding access to the segments_ set.
    base::Mutex mutex_;
  };

  SegmentedTable() = default;
  SegmentedTable(const SegmentedTable&) = delete;
  SegmentedTable& operator=(const SegmentedTable&) = delete;

  // Access the entry at the specified index.
  V8_INLINE Entry& at(Handle handle);
  V8_INLINE const Entry& at(Handle handle) const;

  // Returns true if this table has been initialized.
  V8_INLINE bool is_initialized() const;

  // Allocates a new entry in the given space and return its index.
  //
  // If there are no free entries, then this will extend the space by
  // allocating a new segment.
  // This method is atomic and can be called from background threads.
  V8_INLINE Handle AllocateEntry(Space* space);

  // Attempts to allocate an entry in the given space below the specified index.
  //
  // If there are no free entries at a lower index, this method will fail and
  // return zero. This method will therefore never allocate a new segment.
  // This method is atomic and can be called from background threads.
  V8_INLINE Handle AllocateEntryBelow(Space* space, Handle threshold_index);

  // Try to allocate the first entry of the freelist.
  //
  // This method is mostly a wrapper around an atomic compare-and-swap which
  // replaces the current freelist head with the next entry in the freelist,
  // thereby allocating the entry at the start of the freelist.
  V8_INLINE bool TryAllocateEntryFromFreelist(Space* space,
                                              FreelistHead freelist);

  // Not atomic and should only be used if you have exclusive access to the
  // freelist.
  V8_INLINE Handle
  AllocateEntryFromFreelistNonAtomic(FreelistHead* freelist_head);

  // Free an entry by atomically adding it back to the freelist.
  V8_INLINE void FreeEntry(std::atomic<FreelistHead>* freelist_head,
                           Handle handle);

  // Atomically link a freelist into the current freelist head.
  V8_INLINE FreelistHead LinkFreelist(std::atomic<FreelistHead>* freelist_head,
                                      FreelistHead new_freelist,
                                      Handle last_element);

  // Allocate a new segment in this table.
  //
  // The segment is initialized with freelist entries.
  V8_INLINE std::pair<Segment, FreelistHead> AllocateTableSegment();

  // Free the specified segment of this table.
  //
  // The memory of this segment will afterwards be inaccessible.
  V8_INLINE void FreeTableSegment(Segment segment);

 public:
  // Initializes the given space for use with this table.
  V8_INLINE void InitializeSpace(Space* space);

  // Deallocates all segments owned by the given space.
  V8_INLINE void TearDownSpace(Space* space);

 protected:
  // Initializes the table by reserving the backing memory, allocating an
  // initial segment, and populating the freelist.
  V8_INLINE void Initialize();

  // Deallocates all memory associated with this table.
  V8_INLINE void TearDown();

  // Extends the given space with the given segment.
  V8_INLINE FreelistHead Extend(Space* space, Segment segment);

#ifdef TMP_DEFINE_USE_INDICES
  // Returns the base address of this table.
  Address base() const;

  // The pointer to the base of the virtual address space backing this table.
  // All entry accesses happen through this pointer.
  // It is equivalent to |vas_->base()| and is effectively const after
  // initialization since the backing memory is never reallocated.
  Entry* base_ = nullptr;

  // The virtual address space backing this table.
  // This is used to manage the underlying OS pages, in particular to allocate
  // and free the segments that make up the table.
  VirtualAddressSpace* vas_ = nullptr;
#endif
};

}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_SEGMENTED_TABLE_H_
