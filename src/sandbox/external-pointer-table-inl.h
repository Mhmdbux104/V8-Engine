// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_
#define V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_

#include "src/base/atomicops.h"
#include "src/sandbox/external-pointer-table.h"
#include "src/sandbox/external-pointer.h"
#include "src/utils/allocation.h"

#ifdef V8_SANDBOX_IS_AVAILABLE

namespace v8 {
namespace internal {

void ExternalPointerTable::Init(Isolate* isolate) {
  DCHECK(!is_initialized());

  VirtualAddressSpace* vas = GetPlatformVirtualAddressSpace();

  DCHECK(IsAligned(kExternalPointerTableReservationSize,
                   vas->allocation_granularity()));
  buffer_ = reinterpret_cast<Address*>(vas->AllocatePages(
      VirtualAddressSpace::kNoHint, kExternalPointerTableReservationSize,
      vas->allocation_granularity(), PagePermissions::kNoAccess));
  if (!buffer_) {
    V8::FatalProcessOutOfMemory(
        isolate,
        "Failed to reserve memory for ExternalPointerTable backing buffer");
  }

  DCHECK(IsAligned(kBlockSize, vas->page_size()));
  bool success =
      vas->SetPagePermissions(reinterpret_cast<Address>(buffer_), kBlockSize,
                              PagePermissions::kReadWrite);
  if (!success) {
    V8::FatalProcessOutOfMemory(isolate,
                                "Failed to allocate initial block in "
                                "ExternalPointerTable backing buffer");
  }

  capacity_ = kEntriesPerBlock;

  // Set up the special null entry. This entry must currently contain nullptr
  // so that uninitialized EmbedderDataSlots work correctly. TODO(saelo) maybe
  // make entry non-null once EmbedderDataSlots are properly sandboxified.
  STATIC_ASSERT(kNullExternalPointer == 0);
  buffer_[kNullExternalPointer] = kNullAddress;

  // Build the initial freelist. Entry zero is reserved, and so skipped here.
  BuildFreelist(1, capacity_);
}

void ExternalPointerTable::TearDown() {
  DCHECK(is_initialized());

  CHECK(GetPlatformVirtualAddressSpace()->FreePages(
      reinterpret_cast<Address>(buffer_),
      kExternalPointerTableReservationSize));

  buffer_ = nullptr;
  capacity_ = 0;
  freelist_head_ = 0;
}

Address ExternalPointerTable::Get(uint32_t index,
                                  ExternalPointerTag tag) const {
  DCHECK_LT(index, capacity_);
  DCHECK(!IsFree(index));

  return buffer_[index] & ~tag;
}

void ExternalPointerTable::Set(uint32_t index, Address value,
                               ExternalPointerTag tag) {
  DCHECK_LT(index, capacity_);
  DCHECK_NE(kNullExternalPointer, index);
  DCHECK_EQ(kExternalPointerMarkBit, tag & kExternalPointerMarkBit);
  DCHECK_EQ(0, value & kExternalPointerTagMask);

  buffer_[index] = value | tag;
}

bool ExternalPointerTable::IsValidIndex(uint32_t index) const {
  return index < capacity_ && !IsFree(index);
}

uint32_t ExternalPointerTable::Allocate() {
  DCHECK(is_initialized());

  if (!freelist_head_) {
    // Freelist is empty so grow the table.
    Grow();
  }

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

#endif  // V8_SANDBOX_IS_AVAILABLE

#endif  // V8_SANDBOX_EXTERNAL_POINTER_TABLE_INL_H_
