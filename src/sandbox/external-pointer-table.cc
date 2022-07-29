// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/external-pointer-table.h"

#include <algorithm>

#include "src/execution/isolate.h"
#include "src/logging/counters.h"
#include "src/sandbox/external-pointer-table-inl.h"

#ifdef V8_COMPRESS_POINTERS

namespace v8 {
namespace internal {

static_assert(sizeof(ExternalPointerTable) == ExternalPointerTable::kSize);

uint32_t ExternalPointerTable::Sweep(Isolate* isolate) {
  // There must not be any entry allocations while the table is being swept as
  // that would not be safe. Set the freelist head to this special marker value
  // to better catch any violation of this requirement.
  uint32_t old_freelist_head = base::Relaxed_Load(&freelist_head_);
  base::Release_Store(&freelist_head_, kTableIsCurrentlySweepingMarker);

  // Keep track of the last block (identified by the index of its first entry)
  // that has live entries. Used to decommit empty blocks at the end.
  DCHECK_GE(capacity_, kEntriesPerBlock);
  const uint32_t last_block = capacity_ - kEntriesPerBlock;
  uint32_t last_in_use_block = last_block;

  // When compacting, we can compute the number of unused blocks at the end of
  // the table and skip those during sweeping.
  if (IsCompacting()) {
    uint32_t compaction_area_start = handle_to_index(first_handle_to_compact_);
    DCHECK(IsAligned(compaction_area_start, kEntriesPerBlock));
    // The comparison below needs to be a strict less-than: if next entry on
    // the freelist is the first entry in the compaction area, then we may not
    // have relocated all entries in the compaction area as they are only
    // relocated into entries before the relocation area.
    bool did_complete_compaction =
        old_freelist_head != 0 && old_freelist_head < compaction_area_start;
    if (did_complete_compaction) {
      // All entries past the start of the compaction area are unused.
      last_in_use_block = compaction_area_start - kEntriesPerBlock;
    } else {
      // This means we ended up allocating new entries in the area that we
      // wanted to compact and/or did not create relocation entries for all
      // entries in the compaction area. In that case, we need to scan the
      // entire table.
    }
  }

  // Sweep top to bottom and rebuild the freelist from newly dead and
  // previously freed entries while also clearing the marking bit on live
  // entries. This way, the freelist ends up sorted by index, which helps
  // defragment the table and is required for compaction. This method must run
  // either on the mutator thread or while the mutator is stopped.
  uint32_t current_freelist_size = 0;
  uint32_t current_freelist_head = 0;

  // Skip the special null entry. This also guarantees that the first block
  // will never be decommitted.
  DCHECK_GE(capacity_, 1);
  uint32_t table_end = last_in_use_block + kEntriesPerBlock;
  for (uint32_t i = table_end - 1; i > 0; i--) {
    // No other threads are active during sweep, so there is no need to use
    // atomic operations here.
    Address entry = load(i);
    if (is_relocation_entry(entry)) {
      // Finish relocating an entry: take the pointer to the handle from the
      // relocation entry, copy the entry to its new location, and finally
      // update the handle.
      Address relocation_entry = load(i);
      ExternalPointerHandle* handle_location =
          reinterpret_cast<ExternalPointerHandle*>(
              extract_handle_location_from_relocation_entry(relocation_entry));

      ExternalPointerHandle old_handle = *handle_location;
      ExternalPointerHandle new_handle = index_to_handle(i);
      DCHECK_GE(old_handle, first_handle_to_compact_);
      DCHECK_GT(old_handle, new_handle);

      Address entry_to_relocate = load(handle_to_index(old_handle));
      store(i, clear_mark_bit(entry_to_relocate));

      *handle_location = new_handle;

      // While we know that the old entry is now free, we don't add it to (the
      // start of) the freelist because that would immediately cause new
      // fragmentation when the next entry is allocated. Instead, we assume
      // that the blocks out of which entries are relocated will all be
      // decommitted anyway after this loop.
    } else if (!is_marked(entry)) {
      current_freelist_size++;
      Address entry =
          make_freelist_entry(current_freelist_head, current_freelist_size);
      store(i, entry);
      current_freelist_head = i;
    } else {
      store(i, clear_mark_bit(entry));
    }

    if (last_in_use_block == i) {
      // Finished iterating over the last in-use block. Now see if it is
      // empty.
      if (current_freelist_size == kEntriesPerBlock) {
        // Block is completely empty, so mark it for decommitting.
        last_in_use_block -= kEntriesPerBlock;
        // Freelist is now empty again.
        current_freelist_head = 0;
        current_freelist_size = 0;
      }
    }
  }

  // Decommit all blocks at the end of the table that are not used anymore.
  if (last_in_use_block != last_block) {
    uint32_t new_capacity = last_in_use_block + kEntriesPerBlock;
    DCHECK_LT(new_capacity, capacity_);
    Address new_table_end = buffer_ + new_capacity * sizeof(Address);
    uint32_t bytes_to_decommit = (capacity_ - new_capacity) * sizeof(Address);
    capacity_ = new_capacity;

    VirtualAddressSpace* root_space = GetPlatformVirtualAddressSpace();
    // The pages may contain stale pointers which could be abused by an
    // attacker if they are still accessible, so use Decommit here which
    // guarantees that the pages become inaccessible and will be zeroed out.
    CHECK(root_space->DecommitPages(new_table_end, bytes_to_decommit));
  }

  if (IsCompacting()) {
    StopCompacting();
  }

  base::Release_Store(&freelist_head_, current_freelist_head);

  uint32_t num_active_entries = capacity_ - current_freelist_size;
  isolate->counters()->external_pointers_count()->AddSample(num_active_entries);
  return num_active_entries;
}

uint32_t ExternalPointerTable::Grow() {
  // Freelist should be empty.
  DCHECK_EQ(0, freelist_head_);
  // Mutex must be held when calling this method.
  mutex_->AssertHeld();

  // Grow the table by one block.
  uint32_t old_capacity = capacity_;
  uint32_t new_capacity = old_capacity + kEntriesPerBlock;
  CHECK_LE(new_capacity, kMaxExternalPointers);

  // Failure likely means OOM. TODO(saelo) handle this.
  VirtualAddressSpace* root_space = GetPlatformVirtualAddressSpace();
  DCHECK(IsAligned(kBlockSize, root_space->page_size()));
  CHECK(root_space->SetPagePermissions(buffer_ + old_capacity * sizeof(Address),
                                       kBlockSize,
                                       PagePermissions::kReadWrite));
  capacity_ = new_capacity;

  // Build freelist bottom to top, which might be more cache friendly.
  uint32_t start = std::max<uint32_t>(old_capacity, 1);  // Skip entry zero
  uint32_t last = new_capacity - 1;
  uint32_t current_freelist_size = 1;
  for (uint32_t i = start; i < last; i++) {
    uint32_t next_entry = i + 1;
    store(i, make_freelist_entry(next_entry, current_freelist_size++));
  }
  store(last, make_freelist_entry(0, current_freelist_size));

  // This must be a release store to prevent reordering of the preceeding
  // stores to the freelist from being reordered past this store. See
  // Allocate() for more details.
  base::Release_Store(&freelist_head_, start);
  return start;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS
