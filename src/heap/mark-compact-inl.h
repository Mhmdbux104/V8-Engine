// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MARK_COMPACT_INL_H_
#define V8_HEAP_MARK_COMPACT_INL_H_

#include "src/common/globals.h"
#include "src/heap/mark-compact.h"
#include "src/heap/marking-state-inl.h"
#include "src/heap/marking-visitor-inl.h"
#include "src/heap/marking-worklist-inl.h"
#include "src/heap/marking-worklist.h"
#include "src/heap/objects-visiting-inl.h"
#include "src/heap/remembered-set-inl.h"
#include "src/objects/js-collection-inl.h"
#include "src/objects/transitions.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

void MarkCompactCollector::MarkObject(HeapObject host, HeapObject obj) {
  DCHECK(ReadOnlyHeap::Contains(obj) || heap_->Contains(obj));
  if (marking_state_->TryMark(obj)) {
    local_marking_worklists_->Push(obj);
    if (V8_UNLIKELY(v8_flags.track_retaining_path)) {
      heap_->AddRetainer(host, obj);
    }
  }
}

// static
void MarkCompactCollector::RecordSlot(HeapObject object, ObjectSlot slot,
                                      HeapObject target) {
  RecordSlot(object, HeapObjectSlot(slot), target);
}

// static
void MarkCompactCollector::RecordSlot(HeapObject object, HeapObjectSlot slot,
                                      HeapObject target) {
  MemoryChunk* source_page = MemoryChunk::FromHeapObject(object);
  if (!source_page->ShouldSkipEvacuationSlotRecording()) {
    RecordSlot(source_page, slot, target);
  }
}

// static
void MarkCompactCollector::RecordSlot(MemoryChunk* source_page,
                                      HeapObjectSlot slot, HeapObject target) {
  BasicMemoryChunk* target_page = BasicMemoryChunk::FromHeapObject(target);
  if (target_page->IsEvacuationCandidate()) {
    DCHECK(!IsInterHeapSlot(source_page, target_page));
    if (target_page->IsFlagSet(MemoryChunk::IS_EXECUTABLE)) {
      RememberedSet<OLD_TO_CODE>::Insert<AccessMode::ATOMIC>(source_page,
                                                             slot.address());
    } else {
      RememberedSet<OLD_TO_OLD>::Insert<AccessMode::ATOMIC>(source_page,
                                                            slot.address());
    }
  }
}

// static
bool MarkCompactCollector::IsInterHeapSlot(BasicMemoryChunk* source,
                                           BasicMemoryChunk* target) {
  if (target->InWritableSharedSpace()) {
    return source->heap() != target->heap();
  }
  DCHECK_IMPLIES(target->IsWritable(), source->heap() == target->heap());
  return false;
}

// static
void MarkCompactCollector::RecordInterHeapSlot(HeapObject object,
                                               ObjectSlot slot,
                                               HeapObject target) {
  RecordInterHeapSlot(object, HeapObjectSlot(slot), target);
}

// static
void MarkCompactCollector::RecordInterHeapSlot(HeapObject object,
                                               HeapObjectSlot slot,
                                               HeapObject target) {
  MemoryChunk* source_page = MemoryChunk::FromHeapObject(object);
  // For the young generation there are two cases.
  //
  // In the case of a client GC, all inter-heap slots are released and no
  // pointers need to be updated anyway.
  //
  // In the case of a shared GC, we need to record OLD_TO_SHARED from client
  // heaps' young generation pages.
  RecordInterHeapSlot(source_page, slot, target);
}

// static
void MarkCompactCollector::RecordInterHeapSlot(MemoryChunk* source_page,
                                               HeapObjectSlot slot,
                                               HeapObject target) {
  BasicMemoryChunk* target_page = BasicMemoryChunk::FromHeapObject(target);
  if (IsInterHeapSlot(source_page, target_page)) {
    // Should remember OLD_TO_SHARED as strong if incremental, in case shared GC
    // happens. Local major GC should drop all OLD_TO_SHARED.
    RememberedSet<OLD_TO_SHARED>::Insert<AccessMode::ATOMIC>(source_page,
                                                             slot.address());
  }
}

void MarkCompactCollector::AddTransitionArray(TransitionArray array) {
  local_weak_objects()->transition_arrays_local.Push(array);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MARK_COMPACT_INL_H_
