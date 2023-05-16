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

void ExternalPointerTable::Init() { InitializeTable(); }

void ExternalPointerTable::TearDown() { TearDownTable(); }

uint32_t ExternalPointerTable::SweepAndCompact(Space* space) {
  // There must not be any entry allocations while the table is being swept as
  // that would not be safe. Set the freelist to this special marker value to
  // easily catch any violation of this requirement.
  FreelistHead old_freelist =
      space->freelist_head_.load(std::memory_order_relaxed);
  space->freelist_head_.store(kEntryAllocationIsForbiddenMarker,
                              std::memory_order_relaxed);

  // Keep track of the last segment (identified by the index of its first entry)
  // that has live entries. Used to decommit empty segments at the end.
  DCHECK_GE(capacity(), kEntriesPerSegment);
  const uint32_t last_segment = capacity() - kEntriesPerSegment;
  uint32_t last_in_use_segment = last_segment;

  // When compacting, we can compute the number of unused segments at the end of
  // the table and skip those during sweeping.
  uint32_t start_of_evacuation_area =
      space->start_of_evacuation_area_.load(std::memory_order_relaxed);
  if (space->IsCompacting()) {
    TableCompactionOutcome outcome;
    if (space->CompactingWasAbortedDuringMarking()) {
      // Compaction was aborted during marking because the freelist grew to
      // short. This is not great because now there is no guarantee that any
      // segments will be emtpy and so the entire table needs to be swept.
      outcome = TableCompactionOutcome::kAbortedDuringMarking;
      // Extract the original start_of_evacuation_area value so that the
      // DCHECKs below work correctly.
      start_of_evacuation_area &= ~Space::kCompactionAbortedMarker;
    } else if (old_freelist.is_empty() ||
               old_freelist.next() > start_of_evacuation_area) {
      // In this case, marking finished successfully, but the application
      // afterwards allocated entries inside the area that is being compacted.
      // In this case, we can still compute how many segments at the end of the
      // table are now empty.
      if (!old_freelist.is_empty()) {
        last_in_use_segment =
            RoundDown(old_freelist.next(), kEntriesPerSegment);
      }
      outcome = TableCompactionOutcome::kPartialSuccess;
    } else {
      // Marking was successful so the entire evacuation area is now free.
      last_in_use_segment = start_of_evacuation_area - kEntriesPerSegment;
      outcome = TableCompactionOutcome::kSuccess;
    }
    DCHECK(IsAligned(start_of_evacuation_area, kEntriesPerSegment));

    space->StopCompacting();

    USE(outcome);
    // isolate->counters()->external_pointer_table_compaction_outcome()->AddSample(static_cast<int>(outcome));
  }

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

  // DCHECK(std::is_sorted(space->segments()));
  for (auto segment : base::Reversed(space->segments())) {
    for (uint32_t i = last_index_in(segment); i >= first_index_in(segment);
         i--) {
      auto payload = at(i).GetRawPayload();
      if (payload.ContainsEvacuationEntry()) {
        // Resolve the evacuation entry: take the pointer to the handle from the
        // evacuation entry, copy the entry to its new location, and finally
        // update the handle to point to the new entry.
        // While we now know that the entry being evacuated is free, we don't
        // add it to (the start of) the freelist because that would immediately
        // cause new fragmentation when the next entry is allocated. Instead, we
        // assume that the segments out of which entries are evacuated will all
        // be decommitted anyway after this loop, which is usually the case
        // unless compaction was already aborted during marking.
        ExternalPointerHandle* handle_location =
            reinterpret_cast<ExternalPointerHandle*>(
                payload.ExtractEvacuationEntryHandleLocation());
        ResolveEvacuationEntryDuringSweeping(i, handle_location,
                                             start_of_evacuation_area);
      } else if (!payload.HasMarkBitSet()) {
        at(i).MakeFreelistEntry(current_freelist_head);
        current_freelist_head = i;
        current_freelist_length++;
      } else {
        auto new_payload = payload;
        new_payload.ClearMarkBit();
        at(i).SetRawPayload(new_payload);
      }

      // If a segments at the end of the table is completely empty, we can
      // decommit it afterwards, thereby shrinking the table.
      if (last_in_use_segment == i &&
          current_freelist_length == kEntriesPerSegment) {
        last_in_use_segment -= kEntriesPerSegment;
        // This segment will be decommitted, so the freelist is now empty again.
        current_freelist_head = 0;
        current_freelist_length = 0;
      }
    }
  }

  // Decommit all segments at the end of the table that are not used anymore.
  if (last_in_use_segment != last_segment) {
    uint32_t new_capacity = last_in_use_segment + kEntriesPerSegment;
    Shrink(space, new_capacity);
    DCHECK_EQ(new_capacity, capacity());
  }

  FreelistHead new_freelist(current_freelist_head, current_freelist_length);
  space->freelist_head_.store(new_freelist, std::memory_order_release);
  DCHECK_EQ(space->freelist_length(), current_freelist_length);

  uint32_t num_live_entries = capacity() - current_freelist_length;
  // isolate->counters()->external_pointers_count()->AddSample(num_live_entries);
  return num_live_entries;
}

void ExternalPointerTable::Space::StartCompactingIfNeeded() {
  /*
  // This method may be executed while other threads allocate entries from the
  // freelist or even grow the table, thereby increasing the capacity. In that
  // case, this method may use incorrect data to determine if table compaction
  // is necessary. That's fine however since in the worst case, compaction will
  // simply be aborted right away if the freelist became too small.
  uint32_t num_free_entries = freelist_length();

  // Current (somewhat arbitrary) heuristic: need compacting if the space has >=
  // 1MB of unused entries.
  size_t free_space = size_t{num_free_entries} * kEntrySize;
  bool should_compact = free_space >= 1 * MB;

  if (should_compact) {
    // If we're compacting, attempt to free up the last N segments so that they
    // can be decommitted afterwards.
    uint32_t num_segments_to_clear =
        (num_free_entries / 2) / kEntriesPerSegment;
    uint32_t num_entries_to_evacuate =
        num_segments_to_clear * kEntriesPerSegment;
    uint32_t start_of_evacuation_area =
        current_capacity - num_entries_to_evacuate;
    StartCompacting(start_of_evacuation_area);
  }
  */
}

void ExternalPointerTable::ResolveEvacuationEntryDuringSweeping(
    uint32_t new_index, ExternalPointerHandle* handle_location,
    uint32_t start_of_evacuation_area) {
  ExternalPointerHandle old_handle = *handle_location;
  uint32_t old_index = HandleToIndex(old_handle);
  ExternalPointerHandle new_handle = IndexToHandle(new_index);

  // For the compaction algorithm to work optimally, double initialization
  // of entries is forbidden, see below. This DCHECK can detect double
  // initialization of external pointer fields in debug builds by checking
  // that the old_handle was visited during marking.
  // There's no need to clear the bit from the handle as the handle will be
  // replaced by a new, unmarked handle.
  DCHECK(HandleWasVisitedDuringMarking(old_handle));

  // The following DCHECKs assert that the compaction algorithm works
  // correctly: it always moves an entry from the evacuation area to the
  // front of the table. One reason this invariant can be broken is if an
  // external pointer slot is re-initialized, in which case the old_handle
  // may now also point before the evacuation area. For that reason,
  // re-initialization of external pointer slots is forbidden.
  DCHECK_GE(old_index, start_of_evacuation_area);
  DCHECK_LT(new_index, start_of_evacuation_area);

  auto& new_entry = at(new_index);
  at(old_index).UnmarkAndMigrateInto(new_entry);
  *handle_location = new_handle;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS
