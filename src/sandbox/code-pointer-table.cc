// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/code-pointer-table.h"

#include "src/execution/isolate.h"
#include "src/logging/counters.h"
#include "src/sandbox/code-pointer-table-inl.h"

#ifdef V8_COMPRESS_POINTERS

namespace v8 {
namespace internal {

void CodePointerTable::EnsureInitialized() {
  if (is_initialized()) return;

  InitializeTable();

  // Set up the special null entry.
  static_assert(kNullCodePointerHandle == 0);
  at(0).MakeCodePointerEntry(kNullAddress);
}

void CodePointerTable::TearDown() { TearDownTable(); }

uint32_t CodePointerTable::Sweep(Isolate* isolate) {
  // There must not be any entry allocations while the table is being swept as
  // that would not be safe. Set the freelist to this special marker value to
  // easily catch any violation of this requirement.
  freelist_head_.store(kEntryAllocationIsForbiddenMarker,
                       std::memory_order_relaxed);

  // Keep track of the last block (identified by the index of its first entry)
  // that has live entries. Used to decommit empty blocks at the end.
  DCHECK_GE(capacity(), kEntriesPerBlock);
  const uint32_t last_block = capacity() - kEntriesPerBlock;
  uint32_t last_in_use_block = last_block;
  uint32_t table_end = last_in_use_block + kEntriesPerBlock;

  // Sweep top to bottom and rebuild the freelist from newly dead and
  // previously freed entries while also clearing the marking bit on live
  // entries and resolving evacuation entries table when compacting the table.
  // This way, the freelist ends up sorted by index which already makes the
  // table somewhat self-compacting and is required for the compaction
  // algorithm so that evacuated entries are evacuated to the start of the
  // table. This method must run either on the mutator thread or while the
  // mutator is stopped.
  uint32_t current_freelist_head = 0;
  uint32_t current_freelist_length = 0;

  // Skip the special null entry. This also guarantees that the first block
  // will never be decommitted.
  // The null entry may have been marked as alive (if any live object was
  // referencing it), which is fine, the entry will just keep the bit set.
  for (uint32_t i = table_end - 1; i > 0; i--) {
    if (at(i).IsMarked()) {
      at(i).Unmark();
    } else {
      at(i).MakeFreelistEntry(current_freelist_head);
      current_freelist_head = i;
      current_freelist_length++;
    }

    // If a block at the end of the table is completely empty, we can decommit
    // it afterwards, thereby shrinking the table.
    if (last_in_use_block == i && current_freelist_length == kEntriesPerBlock) {
      last_in_use_block -= kEntriesPerBlock;
      // This block will be decommitted, so the freelist is now empty again.
      current_freelist_head = 0;
      current_freelist_length = 0;
    }
  }

  // Decommit all blocks at the end of the table that are not used anymore.
  if (last_in_use_block != last_block) {
    uint32_t new_capacity = last_in_use_block + kEntriesPerBlock;
    Shrink(new_capacity);
    DCHECK_EQ(new_capacity, capacity());
  }

  FreelistHead new_freelist(current_freelist_head, current_freelist_length);
  freelist_head_.store(new_freelist, std::memory_order_release);
  DCHECK_EQ(freelist_length(), current_freelist_length);

  uint32_t num_live_entries = capacity() - current_freelist_length;
  isolate->counters()->code_pointers_count()->AddSample(num_live_entries);
  return num_live_entries;
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(CodePointerTable,
                                GetProcessWideCodePointerTable)

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS
