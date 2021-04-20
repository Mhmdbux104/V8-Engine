// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/external-pointer-table.h"

#include "src/base/platform/wrappers.h"

namespace v8 {
namespace internal {

void ExternalPointerTable::GrowTable(ExternalPointerTable* table) {
  // TODO(saelo) protect this code path from races with the GC with a mutex or
  // atomic operations.
  // TODO(v8:10391, saelo): overflow check here and in the multiplication below
  uint32_t new_capacity = table->capacity_ + table->capacity_ / 2;
  table->buffer_ = reinterpret_cast<ExternalPointerTableEntry*>(base::Realloc(
      table->buffer_, new_capacity * sizeof(ExternalPointerTableEntry)));
  CHECK(table->buffer_);
  memset(&table->buffer_[table->capacity_], 0,
         (new_capacity - table->capacity_) * sizeof(ExternalPointerTableEntry));
  table->capacity_ = new_capacity;
}

void ExternalPointerTable::sweep() {
  // Sweep top to bottom and rebuild the freelist from newly dead
  // and previously freed entries. This way, the freelist ends up sorted by
  // index, which helps defragment the table.
  // TODO(saelo) there are various data races if this doesn't happen on the main
  // thread.
  // TODO(saelo) could also shrink the table if elements at the end are free.
  DCHECK_GE(length_, 1);
  uint32_t current_elem = 0;
  for (uint32_t i = length_ - 1; i >= 1; i--) {
    // TODO(saelo) the is_free check is probably redundant
    if (!buffer_[i].is_marked() || buffer_[i].is_free()) {
      buffer_[i].make_freelist_entry(current_elem);
      current_elem = i;
    }
    buffer_[i].clear_mark_bit();
  }
  freelist_head_ = current_elem;
}

}  // namespace internal
}  // namespace v8
