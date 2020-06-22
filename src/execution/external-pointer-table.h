// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_
#define V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_

#include "src/utils/utils.h"

namespace v8 {
namespace internal {

static const int kExternalPointerTableInitialCapacity = 1024;

static const uint64_t kExternalPointerTableEntryMarkBit = 1 << 0;
static const uint64_t kExternalPointerTableEntryFreeBit = 1 << 1;

struct V8_EXPORT_PRIVATE ExternalPointerTableEntry {
  ExternalPointer_t payload;
  Address bits;

  void make_freelist_entry(uint32_t next) {
    set_free_bit();
    payload = next;
  }

  bool is_free() { return bits & kExternalPointerTableEntryFreeBit; }
  void set_free_bit() { bits |= kExternalPointerTableEntryFreeBit; }
  void clear_free_bit() { bits &= ~(kExternalPointerTableEntryFreeBit); }

  bool is_marked() { return bits & kExternalPointerTableEntryMarkBit; }
  void set_mark_bit() { bits |= kExternalPointerTableEntryMarkBit; }
  void clear_mark_bit() { bits &= ~kExternalPointerTableEntryMarkBit; }
};

class V8_EXPORT_PRIVATE ExternalPointerTable {
 public:
  ExternalPointerTable()
      : buffer_(reinterpret_cast<ExternalPointerTableEntry*>(
            calloc(kExternalPointerTableInitialCapacity,
                   sizeof(ExternalPointerTableEntry)))),
        length_(1),  // Index 0 is reserved for nullptr
        capacity_(kExternalPointerTableInitialCapacity),
        freelist_head_(0) {}

  ~ExternalPointerTable() { ::free(buffer_); }

  ExternalPointer_t get(uint32_t index) const {
    DCHECK(HAS_SMI_TAG(index));
    index >>= 1;
    CHECK(index < length_);
    DCHECK(!buffer_[index].is_free());
    return buffer_[index].payload;
  }

  void set(uint32_t index, ExternalPointer_t value) {
    DCHECK(HAS_SMI_TAG(index));
    index >>= 1;
    CHECK(index < length_);
    DCHECK(!buffer_[index].is_free());
    buffer_[index].payload = value;
  }

  void mark(uint32_t index) {
    DCHECK(HAS_SMI_TAG(index));
    index >>= 1;
    DCHECK(index < length_);
    buffer_[index].set_mark_bit();
  }

  uint32_t allocate() {
    uint32_t idx;
    if (freelist_head_) {
      // Take from freelist
      idx = freelist_head_;
      DCHECK(idx < length_);
      // The next element in the freelist is stored in the lower 32bits of the
      // entry's payload.
      freelist_head_ = static_cast<uint32_t>(buffer_[idx].payload);
      buffer_[idx].clear_free_bit();
    } else {
      // Free list is empty
      idx = length_++;
      if (idx >= capacity_) {
        GrowTable(this);
      }
    }

    // Table entries are allocated black. Otherwise their color would need
    // to be determined based on the current color of their owner.
    buffer_[idx].set_mark_bit();

    return idx << 1;
  }

  void sweep();

  bool is_valid_index(uint32_t index) const {
    return HAS_SMI_TAG(index) && (index >> 1) < length_ &&
           !buffer_[(index >> 1)].is_free();
  }

  uint32_t size() const { return length_; }

  static void GrowTable(ExternalPointerTable* table);

 private:
  friend class Isolate;

  ExternalPointerTableEntry* buffer_;
  uint32_t length_;
  uint32_t capacity_;
  uint32_t freelist_head_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_EXTERNAL_POINTER_TABLE_H_
