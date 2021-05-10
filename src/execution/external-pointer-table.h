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
  static const int kExternalPointerTableInitialCapacity = 1024;
  static const Address kExternalPointerMarkBit =
      static_cast<Address>(1ULL << 63);

  ExternalPointerTable()
      : buffer_(reinterpret_cast<Address*>(base::Malloc(
            kExternalPointerTableInitialCapacity * sizeof(Address)))),
        length_(1),  // Index 0 is reserved for nullptr
        capacity_(kExternalPointerTableInitialCapacity),
        freelist_head_(0) {
    // Initialize entries to free entries
    // Alternatively, memset(0xff) should also be fine here.
    for (uint32_t i = length_; i < capacity_; i++) {
      buffer_[i] = static_cast<Address>(kExternalPointerFreeEntryTag);
    }
    // Explicitly set up the invalid nullptr entry.
    STATIC_ASSERT(kNullExternalPointer == 0);
    buffer_[kNullExternalPointer] = kNullAddress;
  }

  ~ExternalPointerTable() { base::Free(buffer_); }

  Address get(uint32_t index) const {
    CHECK_LT(index, length_);
    DCHECK(!is_free(index));
    return buffer_[index];
  }

  void set(uint32_t index, Address value) {
    CHECK_LT(index, length_);
    DCHECK_NE(kNullExternalPointer, index);
    DCHECK((value & kExternalPointerMarkBit) == kExternalPointerMarkBit);
    buffer_[index] = value;
  }

  // Called on the GC thread, so has to CAS to avoid races with the mutator.
  void mark(uint32_t index) {
    CHECK_LT(index, length_);
    base::AtomicWord* entry =
        reinterpret_cast<base::AtomicWord*>(&buffer_[index]);
    base::AtomicWord old_val, new_val, cur_val;
    do {
      old_val = buffer_[index];
      new_val = old_val | kExternalPointerMarkBit;
      cur_val = base::Relaxed_CompareAndSwap(entry, old_val, new_val);
    } while (old_val != cur_val);
  }

  void unmark(uint32_t index) {
    DCHECK_LT(index, length_);
    buffer_[index] &= ~kExternalPointerMarkBit;
  }

  bool is_marked(uint32_t index) const {
    DCHECK_LT(index, length_);
    return (buffer_[index] & kExternalPointerMarkBit) ==
           kExternalPointerMarkBit;
  }

  void free(uint32_t index, uint32_t next_free) {
    DCHECK_LT(index, length_);
    Address value = next_free;
    buffer_[index] = value | kExternalPointerFreeEntryTag;
  }

  bool is_free(uint32_t index) const {
    DCHECK_LT(index, length_);
    return (buffer_[index] & kExternalPointerFreeEntryTag) ==
           kExternalPointerFreeEntryTag;
  }

  // Allocates a new entry in the external pointer table. The caller must
  // initialize the entry afterwards through set(). In particular, the caller is
  // responsible for setting the mark bit of the new entry.
  uint32_t allocate() {
    uint32_t index;
    if (freelist_head_) {
      // Take from freelist
      index = freelist_head_;
      DCHECK(index < length_);
      // The next free element is stored in the lower 32 bits of the entry.
      freelist_head_ = static_cast<uint32_t>(buffer_[index]);
    } else {
      // Free list is empty, so take from the end and grow table if necessary.
      index = length_++;
      if (index >= capacity_) {
        GrowTable(this);
      }
    }

    return index;
  }

  void sweep();

  // Returns true if the entry exists and isn't free.
  bool is_valid_index(uint32_t index) const {
    return index < length_ && !is_free(index);
  }

  uint32_t size() const { return length_; }

  static void GrowTable(ExternalPointerTable* table);

 private:
  friend class Isolate;

  Address* buffer_;
  uint32_t length_;
  uint32_t capacity_;
  uint32_t freelist_head_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_
