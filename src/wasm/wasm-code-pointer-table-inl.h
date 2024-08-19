// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_CODE_POINTER_TABLE_INL_H_
#define V8_WASM_WASM_CODE_POINTER_TABLE_INL_H_

#include "src/common/code-memory-access-inl.h"
#include "src/common/segmented-table-inl.h"
#include "src/wasm/wasm-code-pointer-table.h"

#ifdef V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

void WasmCodePointerTableEntry::MakeCodePointerEntry(Address entrypoint) {
  entrypoint_.store(entrypoint, std::memory_order_relaxed);
}

Address WasmCodePointerTableEntry::GetEntrypoint() const {
  return entrypoint_.load(std::memory_order_relaxed);
}

void WasmCodePointerTableEntry::SetEntrypoint(Address value) {
  entrypoint_.store(value, std::memory_order_relaxed);
}

void WasmCodePointerTableEntry::MakeFreelistEntry(uint32_t next_entry_index) {
  entrypoint_.store(next_entry_index, std::memory_order_relaxed);
}

uint32_t WasmCodePointerTableEntry::GetNextFreelistEntryIndex() const {
  return static_cast<uint32_t>(entrypoint_.load(std::memory_order_relaxed));
}

Address WasmCodePointerTable::GetEntrypoint(uint32_t index) const {
  return at(index).GetEntrypoint();
}

void WasmCodePointerTable::SetEntrypoint(uint32_t index, Address value) {
  CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
  SetEntrypointUnlocked(index, value);
}

void WasmCodePointerTable::SetEntrypointUnlocked(uint32_t index,
                                                 Address value) {
  at(index).SetEntrypoint(value);
}

uint32_t WasmCodePointerTable::AllocateAndInitializeEntry(Address entrypoint) {
  uint32_t index = AllocateUninitializedEntry();
  CFIMetadataWriteScope write_scope("WasmCodePointerTable write");
  at(index).MakeCodePointerEntry(entrypoint);
  return index;
}

uint32_t WasmCodePointerTable::AllocateUninitializedEntry() {
  DCHECK(is_initialized());

  while (true) {
    FreelistHead freelist = freelist_head_.load(std::memory_order_acquire);
    if (!freelist.is_empty()) {
      // If the freelist is not empty, try to allocate from it.
      if (!TryAllocateEntry()) {
        // Something changed, retry.
        continue;
      }
      uint32_t allocated_entry = freelist.next();
      return allocated_entry;
    } else {
      // This is essentially DCLP (see
      // https://preshing.com/20130930/double-checked-locking-is-fixed-in-cpp11/)
      // and so requires an acquire load as well as a release store in
      // AllocateTableSegment() to prevent reordering of memory accesses, which
      // could for example cause one thread to read a freelist entry before it
      // has been properly initialized.

      // Freelist is empty. Need to take the lock, then attempt to allocate a
      // new segment if no other thread has done it in the meantime.
      base::MutexGuard guard(&allocation_mutex_);

      // Reload freelist head in case another thread already grew the table.
      freelist = freelist_head_.load(std::memory_order_relaxed);

      if (!freelist.is_empty()) {
        // Something changed, retry.
        continue;
      }

      // Freelist is (still) empty so extend this space by another segment.
      auto [segment, freelist] = AllocateAndInitializeSegment();

      // Take out the first entry before we link it to the freelist_head.
      uint32_t allocated_entry = AllocateEntryFromFreelistNonAtomic(&freelist);

      LinkFreelist(freelist, segment.last_entry());
      return allocated_entry;
    }
  }
}

bool WasmCodePointerTable::TryAllocateEntry() {
  FreelistHead current_freelist_head = freelist_head_.load();
  WasmCodePointerTableEntry& freelist_entry = at(current_freelist_head.next());
  // TODO(sroettger): this access doesn't support concurrent unmap. We could
  // temporarily swap the freelist head with an empty list before reading the
  // next pointer.
  uint32_t next_freelist_entry = freelist_entry.GetNextFreelistEntryIndex();
  FreelistHead new_freelist_head(next_freelist_entry,
                                 current_freelist_head.length() - 1);
  if (!freelist_head_.compare_exchange_strong(current_freelist_head,
                                              new_freelist_head,
                                              std::memory_order_relaxed)) {
    return false;
  }

  // When the CAS succeeded, the entry must've been a freelist entry.
  // Otherwise, this is not guaranteed as another thread may have allocated
  // and overwritten the same entry in the meantime.
  DCHECK_IMPLIES(current_freelist_head.length() > 1,
                 !new_freelist_head.is_empty());
  DCHECK_IMPLIES(current_freelist_head.length() == 1,
                 new_freelist_head.is_empty());

  return true;
}

uint32_t WasmCodePointerTable::AllocateEntryFromFreelistNonAtomic(
    FreelistHead* freelist_head) {
  DCHECK(!freelist_head->is_empty());
  uint32_t index = freelist_head->next();
  uint32_t next_next = at(freelist_head->next()).GetNextFreelistEntryIndex();
  *freelist_head = FreelistHead(next_next, freelist_head->length() - 1);
  return index;
}

void WasmCodePointerTable::FreeEntry(uint32_t entry) {
  LinkFreelist(FreelistHead(entry, 1), entry);
}

WasmCodePointerTable::FreelistHead WasmCodePointerTable::LinkFreelist(
    FreelistHead freelist_to_link, uint32_t last_element) {
  FreelistHead current_head, new_head;
  do {
    current_head = freelist_head_.load();
    new_head = FreelistHead(freelist_to_link.next(),
                            freelist_to_link.length() + current_head.length());

    CFIMetadataWriteScope write_scope("write free list entry");
    at(last_element).MakeFreelistEntry(current_head.next());
    // This must be a release store since we previously wrote the freelist
    // entries in AllocateTableSegment() and we need to prevent the writes from
    // being reordered past this store. See AllocateEntry() for more details.
  } while (!freelist_head_.compare_exchange_strong(current_head, new_head,
                                                   std::memory_order_release));

  return new_head;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_WEBASSEMBLY

#endif  // V8_WASM_WASM_CODE_POINTER_TABLE_INL_H_
