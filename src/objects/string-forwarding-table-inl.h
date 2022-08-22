// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_FORWARDING_TABLE_INL_H_
#define V8_OBJECTS_STRING_FORWARDING_TABLE_INL_H_

#include "src/base/atomicops.h"
#include "src/common/globals.h"
#include "src/objects/name-inl.h"
#include "src/objects/slots-inl.h"
#include "src/objects/slots.h"
#include "src/objects/string-forwarding-table.h"
#include "src/objects/string-inl.h"
// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

class StringForwardingTable::Record final {
 public:
  String original_string(PtrComprCageBase cage_base) const {
    return String::cast(OriginalStringObject(cage_base));
  }

  String forward_string(PtrComprCageBase cage_base) const {
    return String::cast(ForwardStringObject(cage_base));
  }

  inline uint32_t raw_hash(PtrComprCageBase cage_base) const;

  Object OriginalStringObject(PtrComprCageBase cage_base) const {
    return OriginalStringSlot().Acquire_Load(cage_base);
  }

  Object ForwardStringObject(PtrComprCageBase cage_base) const {
    return ForwardStringSlot().Acquire_Load(cage_base);
  }

  void set_original_string(Object object) {
    OriginalStringSlot().Release_Store(object);
  }

  void set_forward_string(Object object) {
    ForwardStringSlot().Release_Store(object);
  }

  inline void SetInternalized(String string, String forward_to);

 private:
  OffHeapObjectSlot OriginalStringSlot() const {
    return OffHeapObjectSlot(&original_string_);
  }

  OffHeapObjectSlot ForwardStringSlot() const {
    return OffHeapObjectSlot(&forward_string_);
  }

  Tagged_t original_string_;
  Tagged_t forward_string_;

  friend class StringForwardingTable::Block;
};

uint32_t StringForwardingTable::Record::raw_hash(
    PtrComprCageBase cage_base) const {
  String internalized = forward_string(cage_base);
  uint32_t raw_hash = internalized.raw_hash_field();
  DCHECK(Name::IsHashFieldComputed(raw_hash));
  return raw_hash;
}

void StringForwardingTable::Record::SetInternalized(String string,
                                                    String forward_to) {
  set_original_string(string);
  set_forward_string(forward_to);
}

int StringForwardingTable::Size() const { return next_free_index_; }

// static
uint32_t StringForwardingTable::BlockForIndex(int index,
                                              uint32_t* index_in_block) {
  DCHECK_GE(index, 0);
  DCHECK_NOT_NULL(index_in_block);
  // The block is the leftmost set bit of the index, corrected by the size
  // of the first block.
  const uint32_t block = kBitsPerInt -
                         base::bits::CountLeadingZeros(
                             static_cast<uint32_t>(index + kInitialBlockSize)) -
                         kInitialBlockSizeHighestBit - 1;
  *index_in_block = IndexInBlock(index, block);
  return block;
}

// static
uint32_t StringForwardingTable::IndexInBlock(int index, uint32_t block) {
  DCHECK_GE(index, 0);
  // Clear out the leftmost set bit (the block) to get the index within the
  // block.
  return static_cast<uint32_t>(index + kInitialBlockSize) &
         ~(1u << (block + kInitialBlockSizeHighestBit));
}

// static
uint32_t StringForwardingTable::CapacityForBlock(uint32_t block) {
  return 1u << (block + kInitialBlockSizeHighestBit);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRING_FORWARDING_TABLE_INL_H_
