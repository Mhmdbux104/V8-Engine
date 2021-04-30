// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/external-pointer-table.h"

#include "src/base/platform/wrappers.h"

namespace v8 {
namespace internal {

void ExternalPointerTable::GrowTable(ExternalPointerTable* table) {
  // TODO(v8:10391, saelo) protect this code path from races with the GC thread.
  // Either by // introducing a lock, or by allocating the table in a continous
  // memory region that either grows downwards or upwards.
  // TODO(v8:10391, saelo): overflow check here and in the multiplication below
  CHECK(false);
  /*uint32_t new_capacity = table->capacity_ + table->capacity_ / 2;
  table->buffer_ = reinterpret_cast<Address*>(
      base::Realloc(table->buffer_, new_capacity * sizeof(Address)));
  CHECK(table->buffer_);
  memset(&table->buffer_[table->capacity_], 0,
         (new_capacity - table->capacity_) * sizeof(Address));
  table->capacity_ = new_capacity;
  */
}

void ExternalPointerTable::sweep(Address table_base) {
  // Sweep top to bottom and rebuild the freelist from newly dead
  // and previously freed entries. This way, the freelist ends up sorted by
  // index, which helps defragment the table.
  // This method must currently run either on the mutator thread or while the
  // mutator is stopped.
  // TODO(v8:10391, saelo) could also shrink the table if elements at the end
  // are free.
  DCHECK_GE(length_, 1);
  uint32_t current_elem = 0;
  for (uint32_t i = length_ - 1; i >= 1; i--) {
    if (!is_marked(table_base, i)) {
      free(table_base, i, current_elem);
      current_elem = i;
    } else {
      unmark(table_base, i);
    }
  }
  freelist_head_ = current_elem;
}

}  // namespace internal
}  // namespace v8
