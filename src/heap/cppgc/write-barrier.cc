// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/internal/write-barrier.h"

#include "include/cppgc/internal/pointer-policies.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marker.h"
#include "src/heap/cppgc/marking-visitor.h"

namespace cppgc {
namespace internal {

void WriteBarrier::MarkingBarrierSlow(const void*, const void* value) {
  if (!value || value == kSentinelPointer) return;

  const BasePage* page = BasePage::FromPayload(value);
  const Heap* heap = page->heap();

  if (!heap->is_incremental_or_concurrent_marking_in_progress()) return;

  MarkValue(page, const_cast<Heap*>(heap), const_cast<void*>(value));
}

void WriteBarrier::MarkValue(const BasePage* page, Heap* heap, void* value) {
  HeapObjectHeader& header = page->ObjectHeaderFromInnerAddress(value);
  if (!header.TryMarkAtomic()) return;

  DCHECK(heap->marker_);

  if (V8_UNLIKELY(MutatorThreadMarkingVisitor::IsInConstruction(header))) {
    // It is assumed that objects on not_fully_constructed_worklist_ are not
    // marked.
    header.Unmark();
    heap->marker_->not_fully_constructed_worklist()->Push(
        Marker::kMutatorThreadId, header.Payload());
    return;
  }

  heap->marker_->write_barrier_worklist()->Push(Marker::kMutatorThreadId,
                                                &header);
}

}  // namespace internal
}  // namespace cppgc
