// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/wasm-code-pointer-table.h"

#include "src/sandbox/external-entity-table-inl.h"
#include "src/sandbox/wasm-code-pointer-table-inl.h"

#ifdef V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

void WasmCodePointerTable::Initialize() {
  ExternalEntityTable<WasmCodePointerTableEntry,
                      kCodePointerTableReservationSize>::Initialize();
  CHECK(ThreadIsolation::WriteProtectMemory(
      base(), kCodePointerTableReservationSize,
      PageAllocator::Permission::kNoAccess));

  InitializeSpace(&space_);
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(WasmCodePointerTable,
                                GetProcessWideWasmCodePointerTable)

void WasmCodePointerTable::SweepSegments() {
  FreelistHead initial_head = space_.freelist_head_.load();
  // if (current_head.length() < 2*kEntriesPerSegment) {
  if (initial_head.is_empty()) {
    return;
  }

  // lock the space mutex?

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
