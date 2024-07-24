// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-code-pointer-table.h"

#include "src/sandbox/external-entity-table-inl.h"
#include "src/wasm/wasm-code-pointer-table-inl.h"

#ifdef V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

void WasmCodePointerTable::Initialize() {
  Base::Initialize();
  CHECK(ThreadIsolation::WriteProtectMemory(
      base(), kCodePointerTableReservationSize,
      PageAllocator::Permission::kNoAccess));
  InitializeSpace(&space_);
}

void WasmCodePointerTable::TearDown() {
  SweepSegments(0);
  TearDownSpace(&space_);
  Base::TearDown();
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(WasmCodePointerTable,
                                GetProcessWideWasmCodePointerTable)

std::vector<uint32_t> WasmCodePointerTable::FreelistToVector(
    WasmCodePointerTable::FreelistHead freelist) {
  std::vector<uint32_t> entries(freelist.length());

  uint32_t entry = freelist.next();
  for (uint32_t i = 0; i < freelist.length(); i++) {
    entries[i] = entry;
    entry = at(entry).GetNextFreelistEntryIndex();
  }

  return entries;
}

WasmCodePointerTable::FreelistHead WasmCodePointerTable::VectorToFreelist(
    std::vector<uint32_t> entries) {
  if (entries.empty()) {
    return FreelistHead();
  }

  FreelistHead new_freelist =
      FreelistHead(entries[0], static_cast<uint32_t>(entries.size()));

  WriteScope write_scope("Freelist write");
  for (size_t i = 0; i < entries.size() - 1; i++) {
    uint32_t entry = entries[i];
    uint32_t next_entry = entries[i + 1];
    at(entry).MakeFreelistEntry(next_entry);
  }

  return new_freelist;
}

void WasmCodePointerTable::SweepSegments(size_t threshold) {
  if (threshold < kEntriesPerSegment) {
    // We need at least a whole empty segment if we want to sweep anything.
    threshold = kEntriesPerSegment;
  }

  FreelistHead initial_head = space_.freelist_head_.load();
  if (initial_head.length() < threshold) {
    return;
  }

  FreelistHead empty_freelist;
  initial_head = space_.freelist_head_.exchange(empty_freelist);
  if (initial_head.length() < threshold) {
    return;
  }

  // We unlinked the whole free list, so we have exclusive access to it at this
  // point.

  // Now search for empty segmets (== all entries are freelist entries) and
  // unlink them.

  std::vector<uint32_t> freelist_entries = FreelistToVector(initial_head);
  std::sort(freelist_entries.begin(), freelist_entries.end());

  // The minimum threshold is kEntriesPerSegment.
  DCHECK_GE(freelist_entries.size(), kEntriesPerSegment);

  std::vector<uint32_t> new_freelist_entries;

  for (size_t i = 0; i < freelist_entries.size(); i++) {
    uint32_t entry = freelist_entries[i];
    Segment segment = Segment::Containing(entry);

    if (segment.first_entry() == entry &&
        i + kEntriesPerSegment - 1 < freelist_entries.size()) {
      uint32_t last_entry = freelist_entries[i + kEntriesPerSegment - 1];
      if (segment.last_entry() == last_entry) {
        {
          // The whole segment is empty. Delete the segment and skip all
          // entries;
          base::MutexGuard lock(&space_.mutex_);
          space_.segments_.erase(segment);
          FreeTableSegment(segment);
        }
        i += kEntriesPerSegment - 1;
        continue;
      }
    }

    new_freelist_entries.push_back(entry);
  }

  if (new_freelist_entries.empty()) {
    return;
  }

  // Finally, add the new freelist back.

  uint32_t last_element = new_freelist_entries.back();
  FreelistHead new_freelist = VectorToFreelist(new_freelist_entries);

  LinkFreelist(&space_.freelist_head_, new_freelist, last_element);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_WEBASSEMBLY
