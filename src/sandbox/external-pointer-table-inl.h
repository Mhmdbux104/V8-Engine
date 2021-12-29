// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
#ifndef V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_
#define V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_

#include "src/sandbox/external-pointer-table.h"

namespace v8 {
namespace internal {

ExternalPointerTable::ExternalPointerTable(VirtualAddressSpace* vas)
    : buffer_(reinterpret_cast<Address*>(vas->AllocatePages(
          VirtualAddressSpace::kNoHint, kExternalPointerTableReservationSize,
          vas->allocation_granularity(), PagePermissions::kNoAccess))),
      capacity_(kEntriesPerBlock),
      freelist_head_(0),
      vas_(vas) {
  DCHECK(IsAligned(kExternalPointerTableReservationSize,
                   vas->allocation_granularity()));
  CHECK(buffer_);

  DCHECK(IsAligned(kBlockSize, vas->page_size()));
  bool success =
      vas->SetPagePermissions(reinterpret_cast<Address>(buffer_), kBlockSize,
                              PagePermissions::kReadWrite);
  CHECK(success);

  // Set up the special null entry. This entry must currently contain nullptr so
  // that uninitialized EmbedderDataSlots work correctly. TODO(saelo) remove
  // this once EmbedderDataSlots are properly sandboxified.
  STATIC_ASSERT(kNullExternalPointer == 0);
  buffer_[kNullExternalPointer] = kNullAddress;

  // Build the initial freelist. Entry zero is reserved, and so skipped here.
  BuildFreelist(1, capacity_);
}

ExternalPointerTable::~ExternalPointerTable() {
  CHECK(vas_->FreePages(reinterpret_cast<Address>(buffer_),
                        kExternalPointerTableReservationSize));
}

Address ExternalPointerTable::Get(uint32_t index) const {
  DCHECK_LT(index, capacity_);
  DCHECK(!IsFree(index));

  return buffer_[index];
}

void ExternalPointerTable::Set(uint32_t index, Address value) {
  DCHECK_LT(index, capacity_);
  DCHECK_NE(kNullExternalPointer, index);
  DCHECK_EQ(kExternalPointerMarkBit, value & kExternalPointerMarkBit);

  buffer_[index] = value;
}

bool ExternalPointerTable::IsValidIndex(uint32_t index) const {
  return index < capacity_ && !IsFree(index);
}

uint32_t ExternalPointerTable::Allocate() {
  if (!freelist_head_) {
    // Freelist is empty so grow the table.
    Grow();
  }

  // Take from freelist.
  DCHECK(freelist_head_);
  uint32_t index = freelist_head_;
  DCHECK_LT(index, capacity_);
  // The next free element is stored in the lower 32 bits of the entry.
  freelist_head_ = static_cast<uint32_t>(buffer_[index]);

  return index;
}

void ExternalPointerTable::Mark(uint32_t index) {
  DCHECK_LT(index, capacity_);
  DCHECK(!IsFree(index));
  STATIC_ASSERT(sizeof(base::AtomicWord) == sizeof(Address));

  base::AtomicWord* entry =
      reinterpret_cast<base::AtomicWord*>(&buffer_[index]);
  base::AtomicWord old_val = *entry;
  base::AtomicWord new_val = old_val | kExternalPointerMarkBit;

  // We don't need to perform the CAS in a loop: if the new value is not equal
  // to the old value, then the mutator must've just written a new value into
  // the entry. This in turn must've set the marking bit already (see
  // ExternalPointerTable::Set), so we don't need to do it again.
  base::AtomicWord val = base::Relaxed_CompareAndSwap(entry, old_val, new_val);
  DCHECK((val == old_val) || (val & kExternalPointerMarkBit));
  USE(val);
}

bool ExternalPointerTable::IsFree(uint32_t index) const {
  DCHECK_LT(index, capacity_);

  return (buffer_[index] & kExternalPointerFreeEntryTag) ==
         kExternalPointerFreeEntryTag;
}

void ExternalPointerTable::Free(uint32_t index, uint32_t next_free) {
  DCHECK_LT(index, capacity_);

  Address value = next_free;
  buffer_[index] = value | kExternalPointerFreeEntryTag;
}

bool ExternalPointerTable::IsMarked(uint32_t index) const {
  DCHECK_LT(index, capacity_);

  return (buffer_[index] & kExternalPointerMarkBit) == kExternalPointerMarkBit;
}

void ExternalPointerTable::Unmark(uint32_t index) {
  DCHECK_LT(index, capacity_);

  buffer_[index] &= ~kExternalPointerMarkBit;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_
