// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_CODE_POINTER_TABLE_INL_H_
#define V8_SANDBOX_CODE_POINTER_TABLE_INL_H_

#include "src/sandbox/code-pointer-table.h"
#include "src/sandbox/external-entity-table-inl.h"

#ifdef V8_COMPRESS_POINTERS

namespace v8 {
namespace internal {

void CodePointerTableEntry::MakeCodePointerEntry(Address value) {
  pointer_.store(value, std::memory_order_relaxed);
  marking_state_.store(1, std::memory_order_relaxed);
}

Address CodePointerTableEntry::GetCodePointer() const {
  auto pointer = pointer_.load(std::memory_order_relaxed);
  DCHECK_NE(pointer, kFreeEntryMarker);
  return pointer;
}

void CodePointerTableEntry::SetCodePointer(Address value) {
  DCHECK_NE(pointer_.load(std::memory_order_relaxed), kFreeEntryMarker);
  pointer_.store(value, std::memory_order_relaxed);
  marking_state_.store(1, std::memory_order_relaxed);
}

void CodePointerTableEntry::MakeFreelistEntry(uint32_t next_entry_index) {
  pointer_.store(kFreeEntryMarker, std::memory_order_relaxed);
  marking_state_.store(0, std::memory_order_relaxed);
  freelist_link_.store(next_entry_index, std::memory_order_relaxed);
}

uint32_t CodePointerTableEntry::GetNextFreelistEntryIndex() const {
  return freelist_link_.load(std::memory_order_relaxed);
}

void CodePointerTableEntry::Mark() {
  uint32_t old_marking_state = 0;
  uint32_t new_marking_state = 1;

  // We don't need to perform the CAS in a loop: if the new value is not equal
  // to the old value, then the mutator must've just written a new value into
  // the entry. This in turn must've set the marking bit already (see e.g.
  // StoreCodePointer), so we don't need to do it again.
  bool success = marking_state_.compare_exchange_strong(
      old_marking_state, new_marking_state, std::memory_order_relaxed);
  DCHECK(success || old_marking_state == 1);
  USE(success);
}

void CodePointerTableEntry::Unmark() {
  // We should not unmark freelist entries.
  DCHECK_NE(pointer_.load(std::memory_order_relaxed), kFreeEntryMarker);
  marking_state_.store(0, std::memory_order_relaxed);
}

bool CodePointerTableEntry::IsMarked() {
  return marking_state_.load(std::memory_order_relaxed);
}

Address CodePointerTable::Get(CodePointerHandle handle) const {
  uint32_t index = HandleToIndex(handle);
  return at(index).GetCodePointer();
}

void CodePointerTable::Set(CodePointerHandle handle, Address value) {
  DCHECK_NE(kNullCodePointerHandle, handle);
  uint32_t index = HandleToIndex(handle);
  at(index).SetCodePointer(value);
}

CodePointerHandle CodePointerTable::AllocateAndInitializeEntry(
    Address initial_value) {
  uint32_t index = AllocateEntry();
  at(index).MakeCodePointerEntry(initial_value);
  return IndexToHandle(index);
}

void CodePointerTable::Mark(CodePointerHandle handle) {
  uint32_t index = HandleToIndex(handle);
  at(index).Mark();
}

uint32_t CodePointerTable::HandleToIndex(CodePointerHandle handle) const {
  uint32_t index = handle >> kCodePointerIndexShift;
  DCHECK_EQ(handle, index << kCodePointerIndexShift);
  DCHECK_LT(index, capacity());
  return index;
}

CodePointerHandle CodePointerTable::IndexToHandle(uint32_t index) const {
  CodePointerHandle handle = index << kCodePointerIndexShift;
  DCHECK_EQ(index, handle >> kCodePointerIndexShift);
  return handle;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS

#endif  // V8_SANDBOX_CODE_POINTER_TABLE_INL_H_
