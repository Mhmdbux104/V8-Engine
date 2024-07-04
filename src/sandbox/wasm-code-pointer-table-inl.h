// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_WASM_CODE_POINTER_TABLE_INL_H_
#define V8_SANDBOX_WASM_CODE_POINTER_TABLE_INL_H_

#include "src/common/code-memory-access-inl.h"
#include "src/sandbox/external-entity-table-inl.h"
#include "src/sandbox/wasm-code-pointer-table.h"

#ifdef V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

void WasmCodePointerTableEntry::MakeCodePointerEntry(Address entrypoint) {
  entrypoint_.store(entrypoint, std::memory_order_relaxed);
  // DCHECK(!IsFreelistEntry());
}

Address WasmCodePointerTableEntry::GetEntrypoint() const {
  // DCHECK(!IsFreelistEntry());
  return entrypoint_.load(std::memory_order_relaxed);
}

void WasmCodePointerTableEntry::SetEntrypoint(Address value) {
  // DCHECK(!IsFreelistEntry());

  entrypoint_.store(value, std::memory_order_relaxed);
}

void WasmCodePointerTableEntry::MakeFreelistEntry(uint32_t next_entry_index) {
  // Address value = kFreeEntryTag | next_entry_index;
  Address value = next_entry_index;
  entrypoint_.store(value, std::memory_order_relaxed);
}

// #ifdef DEBUG
// bool WasmCodePointerTableEntry::IsFreelistEntry() const {
// auto entrypoint = entrypoint_.load(std::memory_order_relaxed);
// return (entrypoint & kFreeEntryTag) == kFreeEntryTag;
// }
// #endif

uint32_t WasmCodePointerTableEntry::GetNextFreelistEntryIndex() const {
  return static_cast<uint32_t>(entrypoint_.load(std::memory_order_relaxed));
}

Address WasmCodePointerTable::GetEntrypoint(
    WasmCodePointerTable::Handle handle) const {
  uint32_t index = HandleToIndex(handle);
  return at(index).GetEntrypoint();
}

void WasmCodePointerTable::SetEntrypoint(WasmCodePointerTable::Handle handle,
                                         Address value) {
  CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
  SetEntrypointUnlocked(handle, value);
}

void WasmCodePointerTable::SetEntrypointUnlocked(
    WasmCodePointerTable::Handle handle, Address value) {
  // DCHECK_NE(kNullCodePointerHandle, handle);
  uint32_t index = HandleToIndex(handle);
  at(index).SetEntrypoint(value);
}

WasmCodePointerTable::Handle WasmCodePointerTable::AllocateAndInitializeEntry(
    Address entrypoint) {
#ifdef DEBUG
  allocation_count_.fetch_add(1);
#endif
  uint32_t index = AllocateEntry(&space_);
  CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
  at(index).MakeCodePointerEntry(entrypoint);
  return IndexToHandle(index);
}

WasmCodePointerTable::Handle
WasmCodePointerTable::AllocateUninitializedEntry() {
#ifdef DEBUG
  allocation_count_.fetch_add(1);
#endif
  uint32_t index = AllocateEntry(&space_);
#ifdef DEBUG
  // We DCHECK during initalization that the entry doesn't have the freelist
  // tag. Clear it in DEBUG mode only, since it requires a write scope.
  CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
  at(index).MakeCodePointerEntry(0);
#endif
  return IndexToHandle(index);
}

void WasmCodePointerTable::FreeEntryUnlocked(
    WasmCodePointerTable::Handle handle) {
#ifdef DEBUG
  allocation_count_.fetch_sub(1);
#endif
  uint32_t index = HandleToIndex(handle);
  FreelistHead current_head, new_head;
  do {
    current_head = space_.freelist_head_.load();
    { at(index).MakeFreelistEntry(current_head.next()); }
    new_head = FreelistHead(index, current_head.length() + 1);
  } while (
      !space_.freelist_head_.compare_exchange_strong(current_head, new_head));

  // TODO(sroettger): call this from gc
  SweepSegments();
}

void WasmCodePointerTable::FreeEntry(WasmCodePointerTable::Handle handle) {
#ifdef DEBUG
  allocation_count_.fetch_sub(1);
#endif
  uint32_t index = HandleToIndex(handle);
  FreelistHead current_head, new_head;
  do {
    current_head = space_.freelist_head_.load();
    {
      CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
      at(index).MakeFreelistEntry(current_head.next());
    }
    new_head = FreelistHead(index, current_head.length() + 1);
  } while (
      !space_.freelist_head_.compare_exchange_strong(current_head, new_head));

  // TODO(sroettger): call this from gc
  SweepSegments();
}

uint32_t WasmCodePointerTable::HandleToIndex(
    WasmCodePointerTable::Handle handle) const {
  // TODO(sroettger): we might want to shift the handle like in the JS code
  // pointer table.
  return handle;
}

WasmCodePointerTable::Handle WasmCodePointerTable::IndexToHandle(
    uint32_t index) const {
  return index;
}

void WasmCodePointerTable::SweepSegments() {
  FreelistHead initial_head = space_.freelist_head_.load();
  // if (current_head.length() < 2*kEntriesPerSegment) {
  if (initial_head.is_empty()) {
    return;
  }

  FreelistHead empty_freelist;
  initial_head = space_.freelist_head_.exchange(empty_freelist);
  if (initial_head.is_empty()) {
    return;
  }

  FreelistHead new_head = initial_head;

  // Assume the head is empty
  // TODO(sroettger): this needs the right memory order. release?
  while (!space_.freelist_head_.compare_exchange_strong(empty_freelist,
                                                        new_head)) {
    // Head wasn't empty. Reset empty_freelist to be empty.
    empty_freelist = FreelistHead();
    FreelistHead modified_head = space_.freelist_head_.exchange(empty_freelist);

    // Check that it didn't change
    if (modified_head.is_empty()) continue;

    // Merge the free lists
    uint32_t last_index = modified_head.next();
    for (uint32_t i = 0; i < modified_head.length() - 1; i++) {
      last_index = at(last_index).GetNextFreelistEntryIndex();
    }
    at(last_index).MakeFreelistEntry(new_head.next());
    new_head = FreelistHead(modified_head.next(),
                            modified_head.length() + new_head.length());

    // Now try again, hopefully it stayed empty this time.
  }
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_WEBASSEMBLY

#endif  // V8_SANDBOX_WASM_CODE_POINTER_TABLE_INL_H_
