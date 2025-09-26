// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/heap-visitor.h"

#include "src/heap/heap-inl.h"
#include "src/heap/heap-visitor-inl.h"
#include "src/heap/mark-compact-inl.h"
#include "src/objects/allocation-site.h"
#include "src/objects/casting-inl.h"
#include "src/objects/js-weak-refs.h"

namespace v8 {
namespace internal {

template <class T>
struct WeakListVisitor;

template <class T>
Tagged<Object> VisitWeakList(Heap* heap, Tagged<Object> list,
                             WeakObjectRetainer* retainer) {
  Tagged<HeapObject> undefined = ReadOnlyRoots(heap).undefined_value();
  Tagged<Object> head = undefined;
  Tagged<T> tail;
  const bool should_record_slots = retainer->ShouldRecordSlots();

  while (list != undefined) {
    // Check whether to keep the candidate in the list.
    Tagged<T> candidate = GCSafeCast<T>(list, heap);

    Tagged<Object> retained = retainer->RetainAs(list);

    // Move to the next element before the WeakNext is cleared.
    list = WeakListVisitor<T>::WeakNext(candidate);

    if (retained != Tagged<Object>()) {
      if (head == undefined) {
        // First element in the list.
        head = retained;
      } else {
        // Subsequent elements in the list.
        DCHECK(!tail.is_null());
        WeakListVisitor<T>::SetWeakNext(heap, tail, Cast<HeapObject>(retained));
        if (should_record_slots) {
          Tagged<HeapObject> slot_holder =
              WeakListVisitor<T>::WeakNextHolder(tail);
          int slot_offset = WeakListVisitor<T>::WeakNextOffset();
          ObjectSlot slot = slot_holder->RawField(slot_offset);
          retainer->RecordSlot(slot_holder, slot, Cast<HeapObject>(retained));
        }
      }
      // Retained object is new tail.
      DCHECK(!IsUndefined(retained, heap->isolate()));
      candidate = GCSafeCast<T>(retained, heap);
      tail = candidate;

      // tail is a live object, visit it.
      WeakListVisitor<T>::VisitLiveObject(heap, tail);
    }
  }

  // Terminate the list if there is one or more elements.
  if (!tail.is_null()) WeakListVisitor<T>::SetWeakNext(heap, tail, undefined);
  return head;
}

template <class T>
static void ClearWeakList(Heap* heap, Tagged<Object> list) {
  Tagged<Object> undefined = ReadOnlyRoots(heap).undefined_value();
  while (list != undefined) {
    Tagged<T> candidate = Cast<T>(list);
    list = WeakListVisitor<T>::WeakNext(candidate);
    WeakListVisitor<T>::SetWeakNext(heap, candidate, undefined);
  }
}

template <>
struct WeakListVisitor<Context> {
  static void SetWeakNext(Heap* heap, Tagged<Context> context,
                          Tagged<HeapObject> next) {
    // Any needed write barriers are handled by
    // `WeakObjectRetainer::RecordSlot`.
    context->SetNoCell(Context::NEXT_CONTEXT_LINK, next,
                       UNSAFE_SKIP_WRITE_BARRIER);
  }

  static Tagged<Object> WeakNext(Tagged<Context> context) {
    return context->next_context_link();
  }

  static Tagged<HeapObject> WeakNextHolder(Tagged<Context> context) {
    return context;
  }

  static int WeakNextOffset() {
    return FixedArray::SizeFor(Context::NEXT_CONTEXT_LINK);
  }

  static void VisitLiveObject(Heap* heap, Tagged<Context> context) {
    DCHECK_EQ(Heap::MARK_COMPACT, heap->gc_state());
    // Record the slots of the weak entries in the native context.
    for (int idx = Context::FIRST_WEAK_SLOT;
         idx < Context::NATIVE_CONTEXT_SLOTS; ++idx) {
      ObjectSlot slot = context->RawField(Context::OffsetOfElementAt(idx));
      MarkCompactCollector::RecordSlot(context, slot, Cast<HeapObject>(*slot));
    }
  }
};

template <>
struct WeakListVisitor<AllocationSiteWithWeakNext> {
  static void SetWeakNext(Heap* heap, Tagged<AllocationSiteWithWeakNext> obj,
                          Tagged<HeapObject> next) {
    // Any needed write barriers are handled by
    // `WeakObjectRetainer::RecordSlot`.
    obj->set_weak_next(
        Cast<UnionOf<Undefined, AllocationSiteWithWeakNext>>(next),
        UNSAFE_SKIP_WRITE_BARRIER);
  }

  static Tagged<Object> WeakNext(Tagged<AllocationSiteWithWeakNext> obj) {
    return obj->weak_next();
  }

  static Tagged<HeapObject> WeakNextHolder(
      Tagged<AllocationSiteWithWeakNext> obj) {
    return obj;
  }

  static int WeakNextOffset() {
    return offsetof(AllocationSiteWithWeakNext, weak_next_);
  }

  static void VisitLiveObject(Heap*, Tagged<AllocationSite>) {}
};

template <>
struct WeakListVisitor<JSFinalizationRegistry> {
  static void SetWeakNext(Heap* heap, Tagged<JSFinalizationRegistry> obj,
                          Tagged<HeapObject> next) {
    // Any needed write barriers are handled by
    // `WeakObjectRetainer::RecordSlot`.
    obj->set_next_dirty(
        GCSafeCast<UnionOf<Undefined, JSFinalizationRegistry>>(next, heap),
        UNSAFE_SKIP_WRITE_BARRIER);
  }

  static Tagged<Object> WeakNext(Tagged<JSFinalizationRegistry> obj) {
    // Use `RawField` instead of `next_dirty` to avoid type checks that don't
    // work with forwarding addresses.
    return obj->RawField(JSFinalizationRegistry::kNextDirtyOffset).load();
  }

  static Tagged<HeapObject> WeakNextHolder(Tagged<JSFinalizationRegistry> obj) {
    return obj;
  }

  static int WeakNextOffset() {
    return JSFinalizationRegistry::kNextDirtyOffset;
  }

  static void VisitLiveObject(Heap* heap, Tagged<JSFinalizationRegistry> obj) {
    heap->set_dirty_js_finalization_registries_list_tail(obj);
  }
};

template Tagged<Object> VisitWeakList<Context>(Heap* heap, Tagged<Object> list,
                                               WeakObjectRetainer* retainer);

template Tagged<Object> VisitWeakList<AllocationSiteWithWeakNext>(
    Heap* heap, Tagged<Object> list, WeakObjectRetainer* retainer);

template Tagged<Object> VisitWeakList<JSFinalizationRegistry>(
    Heap* heap, Tagged<Object> list, WeakObjectRetainer* retainer);
}  // namespace internal
}  // namespace v8
