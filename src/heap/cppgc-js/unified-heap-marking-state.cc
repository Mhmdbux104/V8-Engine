// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc-js/unified-heap-marking-state.h"

#include "include/v8-traced-handle.h"
#include "src/base/logging.h"
#include "src/handles/global-handles.h"
#include "src/heap/combined-heap.h"
#include "src/heap/heap.h"
#include "src/heap/mark-compact.h"
#include "src/heap/marking-worklist-inl.h"

namespace v8 {
namespace internal {

class BasicTracedReferenceExtractor {
 public:
  static Address* ObjectReference(const TracedReferenceBase& ref) {
    return const_cast<Address*>(
        reinterpret_cast<const Address*>(ref.GetSlotThreadSafe()));
  }
};

UnifiedHeapMarkingState::UnifiedHeapMarkingState(
    Heap* heap, MarkingWorklists::Local* local_marking_worklist)
    : heap_(heap), local_marking_worklist_(local_marking_worklist) {}

void UnifiedHeapMarkingState::UpdateWorklists(
    Heap* heap, MarkingWorklists::Local* local_marking_worklist) {
  heap_ = heap;
  local_marking_worklist_ = local_marking_worklist;
}

void UnifiedHeapMarkingState::MarkAndPush(
    const TracedReferenceBase& reference) {
  // The same visitor is used in testing scenarios without attaching the heap to
  // an Isolate under the assumption that no non-empty v8 references are found.
  // Having the following DCHECK crash means that the heap is in detached mode
  // but we find traceable pointers into an Isolate.
  DCHECK_NOT_NULL(heap_);
  DCHECK_NOT_NULL(local_marking_worklist_);

  Address* global_handle_location =
      BasicTracedReferenceExtractor::ObjectReference(reference);
  DCHECK(global_handle_location);

  GlobalHandles::MarkTraced(global_handle_location);
  Object object(reinterpret_cast<std::atomic<Address>*>(global_handle_location)
                    ->load(std::memory_order_relaxed));
  if (!object.IsHeapObject()) {
    // The embedder is not aware of whether numbers are materialized as heap
    // objects are just passed around as Smis.
    return;
  }
  HeapObject heap_object = HeapObject::cast(object);
  if (heap_->mark_compact_collector()->marking_state()->WhiteToGrey(
          heap_object)) {
    local_marking_worklist_->Push(heap_object);
  }
  if (V8_UNLIKELY(FLAG_track_retaining_path)) {
    heap_->AddRetainingRoot(Root::kWrapperTracing, heap_object);
  }
}

}  // namespace internal
}  // namespace v8
