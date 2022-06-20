// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_CHUNK_INL_H_
#define V8_HEAP_MEMORY_CHUNK_INL_H_

#include "src/heap/memory-chunk.h"
#include "src/heap/spaces-inl.h"

namespace v8 {
namespace internal {

void MemoryChunk::IncrementExternalBackingStoreBytes(
    ExternalBackingStoreType type, size_t amount) {
#ifndef V8_ENABLE_THIRD_PARTY_HEAP
  base::CheckedIncrement(&external_backing_store_bytes_[type], amount);
  owner()->IncrementExternalBackingStoreBytes(type, amount);
#endif
}

void MemoryChunk::DecrementExternalBackingStoreBytes(
    ExternalBackingStoreType type, size_t amount) {
#ifndef V8_ENABLE_THIRD_PARTY_HEAP
  base::CheckedDecrement(&external_backing_store_bytes_[type], amount);
  owner()->DecrementExternalBackingStoreBytes(type, amount);
#endif
}

void MemoryChunk::MoveExternalBackingStoreBytes(ExternalBackingStoreType type,
                                                MemoryChunk* from,
                                                MemoryChunk* to,
                                                size_t amount) {
  DCHECK_NOT_NULL(from->owner());
  DCHECK_NOT_NULL(to->owner());
  base::CheckedDecrement(&(from->external_backing_store_bytes_[type]), amount);
  base::CheckedIncrement(&(to->external_backing_store_bytes_[type]), amount);
  Space::MoveExternalBackingStoreBytes(type, from->owner(), to->owner(),
                                       amount);
}

AllocationSpace MemoryChunk::owner_identity() const {
  if (InReadOnlySpace()) return RO_SPACE;
  return owner()->identity();
}

#ifdef V8_ENABLE_CONSERVATIVE_STACK_SCANNING
Address MemoryChunk::FindBasePtr(Address maybe_inner_ptr) const {
  // TODO(v8:12851): If this implementation is selected for landing:
  // 1. This function will have to be refactored. Most of the bit hacking
  //    belongs to some reverse-iterator abstraction for bitmaps.
  // 2. Unit tests will have to be added.
  const Page* page = Page::FromAddress(maybe_inner_ptr);
  Bitmap* bitmap = page->marking_bitmap<AccessMode::NON_ATOMIC>();
  MarkBit::CellType* cells = bitmap->cells();
  uint32_t index = page->AddressToMarkbitIndex(maybe_inner_ptr);
  unsigned int cell_index = Bitmap::IndexToCell(index);
  MarkBit::CellType mask = 1u << Bitmap::IndexInCell(index);
  MarkBit::CellType cell = cells[cell_index];
  // If the markbit is set, then we have an object that does not need be marked.
  if ((cell & mask) != 0) return kNullAddress;
  // Clear the bits corresponding to higher addresses in the cell.
  cell &= ((~static_cast<MarkBit::CellType>(0)) >>
           (Bitmap::kBitsPerCell - Bitmap::IndexInCell(index) - 1));
  // Find the start of a valid object by traversing the bitmap backwards, until
  // we find a markbit that is set and whose previous markbit (if it exists) is
  // not set.
  uint32_t object_index;
  while (cell == 0 && cell_index > 0) cell = cells[--cell_index];
  if (cell == 0) {
    // There is no cell with a set markbit, we reached the start of the page.
    object_index = 0;
  } else {
    uint32_t leading_zeros = base::bits::CountLeadingZeros(cell);
    uint32_t leftmost_ones =
        base::bits::CountLeadingZeros(~(cell << leading_zeros));
    uint32_t index_of_last_leftmost_one =
        Bitmap::kBitsPerCell - leading_zeros - leftmost_ones;
    if (index_of_last_leftmost_one > 0) {
      // The leftmost contiguous sequence of set bits does not reach the start
      // of the cell.
      object_index =
          cell_index * Bitmap::kBitsPerCell + index_of_last_leftmost_one;
    } else {
      // The leftmost contiguous sequence of set bits reaches the start of the
      // cell. We must keep traversing backwards until we find the first markbit
      // that is not set.
      if (cell_index == 0) {
        object_index = 0;
      } else {
        do {
          cell = cells[--cell_index];
        } while (~cell == 0 && cell_index > 0);
        if (~cell == 0) {
          // There is no cell with a clear markbit, we reached the start of the
          // page.
          object_index = 0;
        } else {
          uint32_t leading_ones = base::bits::CountLeadingZeros(~cell);
          uint32_t index_of_last_leading_one =
              Bitmap::kBitsPerCell - leading_ones;
          DCHECK_LT(0, index_of_last_leading_one);
          object_index =
              cell_index * Bitmap::kBitsPerCell + index_of_last_leading_one;
        }
      }
    }
  }
  // Iterate through the objects in the page forwards, until we find the object
  // containing maybe_inner_pointer.
  Address base_ptr = page->MarkbitIndexToAddress(object_index);
  const Address limit = page->area_end();
  PtrComprCageBase cage_base{heap()->isolate()};
  while (base_ptr < limit) {
    if (maybe_inner_ptr < base_ptr) break;
    const int size = HeapObject::FromAddress(base_ptr).Size(cage_base);
    if (maybe_inner_ptr < base_ptr + size) return base_ptr;
    base_ptr += size;
    DCHECK_LE(base_ptr, limit);
  }
  return kNullAddress;
}
#endif  // V8_ENABLE_CONSERVATIVE_STACK_SCANNING

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MEMORY_CHUNK_INL_H_
