// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MARKING_INL_H_
#define V8_HEAP_MARKING_INL_H_

#include "src/heap/heap-inl.h"
#include "src/heap/marking.h"
#include "src/heap/spaces.h"

namespace v8::internal {

LiveObjectRange::iterator::iterator() : cage_base_(kNullAddress) {}

LiveObjectRange::iterator::iterator(const Page* page)
    : page_(page),
      cells_(page->marking_bitmap<AccessMode::ATOMIC>()->cells()),
      cage_base_(page->heap()->isolate()),
      current_cell_index_(
          Bitmap::IndexToCell(Bitmap::AddressToIndex(page->area_start()))),
      current_cell_(cells_[current_cell_index_]) {
  AdvanceToNextValidObject();
}

LiveObjectRange::iterator& LiveObjectRange::iterator::operator++() {
  AdvanceToNextValidObject();
  return *this;
}

LiveObjectRange::iterator LiveObjectRange::iterator::operator++(int) {
  iterator retval = *this;
  ++(*this);
  return retval;
}

void LiveObjectRange::iterator::AdvanceToNextValidObject() {
  // If we found a regular object we are done. In case of free space, we
  // need to continue.
  //
  // Reading the instance type of the map is safe here even in the presence
  // of the mutator writing a new Map because Map objects are published with
  // release stores (or are otherwise read-only).
  while (AdvanceToNextMarkedObject() &&
         InstanceTypeChecker::IsFreeSpaceOrFiller(current_map_)) {
  }
}

bool LiveObjectRange::iterator::AdvanceToNextMarkedObject() {
  // The following block moves the iterator to the next cell from the current
  // object. This means skipping all possibly set mark bits (in case of black
  // allocation).
  if (!current_object_.is_null()) {
    // Compute an end address that is inclusive. This allows clearing the cell
    // up and including the end address. This works for one word fillers as
    // well as other objects.
    Address end = current_object_.address() + current_size_ - kTaggedSize;
    // Move to the corresponding cell of the end index.
    const auto end_mark_bit_index = Bitmap::AddressToIndex(end);
    const auto end_cell_index = Bitmap::IndexToCell(end_mark_bit_index);
    DCHECK_GE(end_cell_index, current_cell_index_);
    if (end_cell_index > current_cell_index_) {
      current_cell_index_ = end_cell_index;
      current_cell_ = cells_[current_cell_index_];
      DCHECK_LT(current_cell_index_, Bitmap::kCellsCount);
    }
    // In the current cell, clear all bits including end index.
    const MarkBit::CellType end_index_mask =
        Bitmap::IndexInCellMask(end_mark_bit_index);
    // We want to create a mask that's inclusive of the end index and clear
    // all other bits.
    current_cell_ &= ~((end_index_mask << 1) - 1);
    current_object_ = HeapObject();
  }
  // The next block finds any marked object starting from the current cell.
  while (true) {
    if (current_cell_) {
      const auto trailing_zeros = base::bits::CountTrailingZeros(current_cell_);
      Address current_cell_base =
          page_->address() + Bitmap::IndexToBase(current_cell_index_);
      Address object_address = current_cell_base + trailing_zeros * kTaggedSize;
      // The object may be a filler which we want to skip.
      current_object_ = HeapObject::FromAddress(object_address);
      current_map_ = current_object_.map(cage_base_, kAcquireLoad);
      DCHECK(MapWord::IsMapOrForwarded(current_map_));
      current_size_ = ALIGN_TO_ALLOCATION_ALIGNMENT(
          current_object_.SizeFromMap(current_map_));
      CHECK(page_->ContainsLimit(object_address + current_size_));
      return true;
    }
    if (++current_cell_index_ >= Bitmap::kCellsCount) break;
    current_cell_ = cells_[current_cell_index_];
  }
  return false;
}

LiveObjectRange::iterator LiveObjectRange::begin() { return iterator(page_); }

LiveObjectRange::iterator LiveObjectRange::end() { return iterator(); }

}  // namespace v8::internal

#endif  // V8_HEAP_MARKING_INL_H_
