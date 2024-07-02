// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_LEAPTIERING_TABLE_INL_H_
#define V8_SANDBOX_LEAPTIERING_TABLE_INL_H_

#include "src/common/code-memory-access-inl.h"
#include "src/sandbox/external-entity-table-inl.h"
#include "src/sandbox/leaptiering-table.h"

#ifdef V8_ENABLE_SANDBOX

namespace v8 {
namespace internal {

void LeaptieringEntry::MakeLeaptieringEntry(Address code, Address entrypoint,
                                            uint16_t parameter_count,
                                            bool mark_as_alive) {
  DCHECK_EQ(code & kMarkingBit, 0);
  DCHECK_EQ(entrypoint >> kLeaptieringHandleShift, 0);

  if (mark_as_alive) code |= kMarkingBit;
  entrypoint_.store(entrypoint, std::memory_order_relaxed);
  object_.store(code, std::memory_order_relaxed);
}

void LeaptieringEntry::MakeFreelistEntry(uint32_t next_entry_index) {
  Address value = kFreeEntryTag | next_entry_index;
  entrypoint_.store(value, std::memory_order_relaxed);
  object_.store(kNullAddress, std::memory_order_relaxed);
}

bool LeaptieringEntry::IsFreelistEntry() const {
  auto entrypoint = entrypoint_.load(std::memory_order_relaxed);
  return (entrypoint & kFreeEntryTag) == kFreeEntryTag;
}

uint32_t LeaptieringEntry::GetNextFreelistEntryIndex() const {
  return static_cast<uint32_t>(entrypoint_.load(std::memory_order_relaxed));
}

void LeaptieringEntry::Mark() {
  Address old_value = object_.load(std::memory_order_relaxed);
  Address new_value = old_value | kMarkingBit;

  // We don't need to perform the CAS in a loop since it can only fail if a new
  // value has been written into the entry. This, however, will also have set
  // the marking bit.
  bool success = object_.compare_exchange_strong(old_value, new_value,
                                                 std::memory_order_relaxed);
  DCHECK(success || (old_value & kMarkingBit) == kMarkingBit);
  USE(success);
}

void LeaptieringEntry::Unmark() {
  Address value = object_.load(std::memory_order_relaxed);
  value &= ~kMarkingBit;
  object_.store(value, std::memory_order_relaxed);
}

bool LeaptieringEntry::IsMarked() const {
  Address value = object_.load(std::memory_order_relaxed);
  return value & kMarkingBit;
}

LeaptieringHandle LeaptieringTable::AllocateAndInitializeEntry(
    Space* space, Address code, Address entrypoint, uint16_t parameter_count) {
  DCHECK(space->BelongsTo(this));
  uint32_t index = AllocateEntry(space);
  CFIMetadataWriteScope write_scope("LeaptieringTable write");
  at(index).MakeLeaptieringEntry(code, entrypoint, parameter_count,
                                 space->allocate_black());
  return IndexToHandle(index);
}

void LeaptieringTable::Mark(Space* space, LeaptieringHandle handle) {
  DCHECK(space->BelongsTo(this));
  uint32_t index = HandleToIndex(handle);
  DCHECK(space->Contains(index));

  CFIMetadataWriteScope write_scope("LeaptieringTable write");
  at(index).Mark();
}

template <typename Callback>
void LeaptieringTable::IterateActiveEntriesIn(Space* space, Callback callback) {
  IterateEntriesIn(space, [&](uint32_t index) {
    if (!at(index).IsFreelistEntry()) {
      callback(IndexToHandle(index));
    }
  });
}

uint32_t LeaptieringTable::HandleToIndex(LeaptieringHandle handle) const {
  uint32_t index = handle >> kLeaptieringHandleShift;
  DCHECK_EQ(handle, index << kLeaptieringHandleShift);
  return index;
}

LeaptieringHandle LeaptieringTable::IndexToHandle(uint32_t index) const {
  LeaptieringHandle handle = index << kLeaptieringHandleShift;
  DCHECK_EQ(index, handle >> kLeaptieringHandleShift);
  return handle;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_SANDBOX

#endif  // V8_SANDBOX_LEAPTIERING_TABLE_INL_H_
