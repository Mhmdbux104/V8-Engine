// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_TABLE_INL_H_
#define V8_OBJECTS_STRING_TABLE_INL_H_

#include "src/objects/string-table.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

StringTableKey::StringTableKey(uint32_t raw_hash_field, int length)
    : raw_hash_field_(raw_hash_field), length_(length) {}

void StringTableKey::set_raw_hash_field(uint32_t raw_hash_field) {
  raw_hash_field_ = raw_hash_field;
}

uint32_t StringTableKey::hash() const {
  return Name::HashBits::decode(raw_hash_field_);
}

unsigned int StringForwardingTable::PageForIndex(int index) const {
  DCHECK_GE(index, 0);
  // The page is the leftmost set bit of the index, corrected by the size
  // of the first page.
  return kBitsPerInt -
         base::bits::CountLeadingZeros(
             static_cast<unsigned int>(index + kInitialPageSize)) -
         kInitialPageSizeHighestBit - 1;
}

unsigned int StringForwardingTable::IndexInPage(int index,
                                                unsigned int page) const {
  DCHECK_GE(index, 0);
  DCHECK_EQ(PageForIndex(index), page);
  // Clear out the leftmost set bit (the page) to get the index within the page.
  return static_cast<unsigned int>(index + kInitialPageSize) &
         ~(1u << (page + kInitialPageSizeHighestBit));
}

unsigned int StringForwardingTable::CapacityForPage(unsigned int page) const {
  return 1u << (page + kInitialPageSizeHighestBit);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRING_TABLE_INL_H_
