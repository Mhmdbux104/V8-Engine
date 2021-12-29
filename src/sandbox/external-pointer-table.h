// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_EXTERNAL_POINTER_TABLE_H_
#define V8_SANDBOX_EXTERNAL_POINTER_TABLE_H_

#include "include/v8config.h"
#include "src/common/globals.h"

#ifdef V8_SANDBOX_IS_AVAILABLE

namespace v8 {
namespace internal {

class Isolate;

class V8_EXPORT_PRIVATE ExternalPointerTable {
 public:
  ExternalPointerTable() = default;

  // Initializes this external pointer table by reserving the backing memory
  // and initializing the freelist.
  inline void Init(Isolate* isolate);

  // Resets this external pointer table and deletes all associated memory.
  inline void TearDown();

  // Retrieves the entry at the given index.
  inline Address Get(uint32_t index) const;

  // Sets the entry at the given index to the given value.
  inline void Set(uint32_t index, Address value);

  // The address of the buffer backing this table. For use in JIT.
  Address buffer_address() { return reinterpret_cast<Address>(buffer_); }

  // Returns true if the entry exists and isn't free.
  inline bool IsValidIndex(uint32_t index) const;

  // Allocates a new entry in the external pointer table. The caller must
  // initialize the entry afterwards through set(). In particular, the caller is
  // responsible for setting the mark bit of the new entry.
  // TODO(saelo) this can fail, in which case we should probably do GC + retry.
  inline uint32_t Allocate();

  // Runtime function called from CSA. Internally just calls Allocate().
  static uint32_t AllocateEntry(ExternalPointerTable* table);

  // Marks the specified entry as alive.
  // Called on the GC thread, so has to CAS to avoid races with the mutator.
  inline void Mark(uint32_t index);

  // Frees unmarked entries. Called by the GC either on the mutator thread or
  // while that thread is stopped. Returns the number of live entries after
  // sweeping.
  uint32_t Sweep();

 private:
  // Required for Isolate::CheckIsolateLayout().
  friend class Isolate;

  // An external pointer table grows in blocks of this size. This is also the
  // initial size of the table.
  static const size_t kBlockSize = 64 * KB;
  static const size_t kEntriesPerBlock = kBlockSize / kSystemPointerSize;

  static const Address kExternalPointerMarkBit = 1ULL << 63;

  // Returns true if this external pointer table has been initialized.
  bool is_initialized() { return buffer_ != nullptr; }

  // Extends the table and adds newly created entries to the freelist.
  // TODO(saelo) this can fail and so should probably return bool.
  void Grow();

  // Returns whether the specified entry is on the freelist.
  inline bool IsFree(uint32_t index) const;

  // Adds the specified entry to the freelist, in front of |next_free|.
  inline void Free(uint32_t index, uint32_t next_free);

  // Adds all entries between start and end to the freelist.
  void BuildFreelist(uint32_t start, uint32_t end);

  // Returns whether the specified entry is marked as alive.
  inline bool IsMarked(uint32_t index) const;

  // Removes the mark bit from the specified entry.
  inline void Unmark(uint32_t index);

  // The buffer backing this table. This is const after initialization.
  Address* buffer_ = nullptr;

  // The current capacity of this table, which is the number of usable entries.
  uint32_t capacity_ = 0;

  // The index of the first entry on the freelist or zero if the list is empty.
  uint32_t freelist_head_ = 0;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_IS_AVAILABLE

#endif  // V8_SANDBOX_EXTERNAL_POINTER_TABLE_H_
