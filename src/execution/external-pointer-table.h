// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_
#define V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_

#include "src/base/atomicops.h"
#include "src/base/platform/wrappers.h"
#include "src/common/external-pointer.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

class V8_EXPORT_PRIVATE ExternalPointerTable {
 public:
  static const Address kExternalPointerMarkBit =
      static_cast<Address>(1ULL << 63);

  ExternalPointerTable()
      : length_(1),  // Index 0 is reserved for nullptr
        capacity_(100 * 1024 * 1024 / 8),
        freelist_head_(0) {
    // Explicitly set up the invalid nullptr entry.
    STATIC_ASSERT(kNullExternalPointer == 0);
    // buffer_[kNullExternalPointer] = kNullAddress;
  }

  ~ExternalPointerTable() {}

  Address get(Address table_base, uint32_t index) const {
    DCHECK_LT(index, length_);
    DCHECK(!is_free(table_base, index));
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    return *entry;
  }

  void set(Address table_base, uint32_t index, Address value) {
    DCHECK_LT(index, length_);
    DCHECK_NE(kNullExternalPointer, index);
    DCHECK(!is_free(table_base, index));
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    *entry = value;
  }

  // Called on the GC thread, so has to CAS to avoid races with the mutator.
  void mark(Address table_base, uint32_t index) {
    DCHECK_LT(index, length_);
    base::AtomicWord* entry = reinterpret_cast<base::AtomicWord*>(
        table_base - (index + 1) * sizeof(Address));
    base::AtomicWord old_val, new_val, cur_val;
    do {
      old_val = *entry;
      new_val = old_val | kExternalPointerMarkBit;
      cur_val = base::Relaxed_CompareAndSwap(entry, old_val, new_val);
    } while (old_val != cur_val);
  }

  void unmark(Address table_base, uint32_t index) {
    DCHECK_LT(index, length_);
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    *entry &= ~kExternalPointerMarkBit;
  }

  bool is_marked(Address table_base, uint32_t index) const {
    DCHECK_LT(index, length_);
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    return (*entry & kExternalPointerMarkBit) == kExternalPointerMarkBit;
  }

  void free(Address table_base, uint32_t index, uint32_t next_free) {
    DCHECK_LT(index, length_);
    Address value = next_free;
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    *entry = value | kExternalPointerFreeEntryTag;
  }

  bool is_free(Address table_base, uint32_t index) const {
    DCHECK_LT(index, length_);
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    return (*entry & kExternalPointerFreeEntryTag) ==
           kExternalPointerFreeEntryTag;
  }

  uint32_t allocate(Address table_base) {
    uint32_t index;
    if (freelist_head_) {
      // Take from freelist
      index = freelist_head_;
      DCHECK(index < length_);
      // The next free element is stored in the lower 32 bits of the entry.
      Address* entry = reinterpret_cast<Address*>(
          table_base - (index + 1) * sizeof(Address));
      freelist_head_ = static_cast<uint32_t>(*entry);
    } else {
      // Free list is empty, so take from the end and grow table if necessary.
      index = length_++;
      if (index >= capacity_) {
        GrowTable(this);
      }
    }

    // Set the entry to the empty entry value. This also marks the entry alive.
    Address* entry =
        reinterpret_cast<Address*>(table_base - (index + 1) * sizeof(Address));
    *entry = static_cast<Address>(kExternalPointerEmptyEntryTag);

    return index;
  }

  void sweep(Address table_base);

  // Returns true if the entry exists and isn't free.
  bool is_valid_index(Address table_base, uint32_t index) const {
    return index < length_ && !is_free(table_base, index);
  }

  uint32_t size() const { return length_; }

  static void GrowTable(ExternalPointerTable* table);

 private:
  friend class Isolate;

  uint32_t length_;
  uint32_t capacity_;
  uint32_t freelist_head_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_
