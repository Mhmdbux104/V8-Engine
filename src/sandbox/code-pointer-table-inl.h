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

void CodePointerTableEntry::MakeCodePointerEntry(Address entrypoint,
                                                 Address code_object) {
  entrypoint_.store(entrypoint, std::memory_order_relaxed);
  code_object_.store(code_object, std::memory_order_relaxed);
}

Address CodePointerTableEntry::GetEntrypoint() const {
  DCHECK(!IsFreelistEntry());
  return entrypoint_.load(std::memory_order_relaxed);
}

void CodePointerTableEntry::SetEntrypoint(Address value) {
  DCHECK(!IsFreelistEntry());
  entrypoint_.store(value, std::memory_order_relaxed);
}

Address CodePointerTableEntry::GetCodeObject() const {
  DCHECK(!IsFreelistEntry());
  return code_object_.load(std::memory_order_relaxed);
}

void CodePointerTableEntry::SetCodeObject(Address value) {
  DCHECK(!IsFreelistEntry());
  code_object_.store(value, std::memory_order_relaxed);
}

void CodePointerTableEntry::MakeFreelistEntry(uint32_t next_entry_index) {
  Address value = kFreeEntryTag | next_entry_index;
  entrypoint_.store(value, std::memory_order_relaxed);
  code_object_.store(kNullAddress, std::memory_order_relaxed);
}

uint32_t CodePointerTableEntry::GetNextFreelistEntryIndex() const {
  return static_cast<uint32_t>(entrypoint_.load(std::memory_order_relaxed));
}

bool CodePointerTableEntry::IsFreelistEntry() const {
  auto entrypoint = entrypoint_.load(std::memory_order_relaxed);
  return (entrypoint & kFreeEntryTag) == kFreeEntryTag;
}

Address CodePointerTable::Get(CodePointerHandle handle) const {
  uint32_t index = HandleToIndex(handle);
  return at(index).GetEntrypoint();
}

Address CodePointerTable::GetCodeObject(CodePointerHandle handle) const {
  uint32_t index = HandleToIndex(handle);
  return at(index).GetCodeObject();
}

void CodePointerTable::Set(CodePointerHandle handle, Address value) {
  DCHECK_NE(kNullCodePointerHandle, handle);
  uint32_t index = HandleToIndex(handle);
  at(index).SetEntrypoint(value);
}

void CodePointerTable::SetCodeObject(CodePointerHandle handle, Address value) {
  DCHECK_NE(kNullCodePointerHandle, handle);
  uint32_t index = HandleToIndex(handle);
  at(index).SetCodeObject(value);
}

CodePointerHandle CodePointerTable::AllocateAndInitializeEntry(
    Address entrypoint, Address code_object) {
  uint32_t index = AllocateEntry();
  at(index).MakeCodePointerEntry(entrypoint, code_object);
  return IndexToHandle(index);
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
