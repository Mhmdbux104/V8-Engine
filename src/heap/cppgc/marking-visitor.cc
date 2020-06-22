// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marking-visitor.h"

#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/visitor.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-page-inl.h"
#include "src/heap/cppgc/heap.h"

namespace cppgc {
namespace internal {

MarkingVisitor::MarkingVisitor(
    cppgc::Visitor& visitor, StackVisitor& stack_visitor,
    ConservativeTracingVisitor& conservative_visitor, HeapBase& heap,
    Marker::MarkingWorklist* marking_worklist,
    Marker::NotFullyConstructedWorklist* not_fully_constructed_worklist,
    Marker::WeakCallbackWorklist* weak_callback_worklist, int task_id)
    :  // ConservativeTracingVisitor(heap, *heap.page_backend()),
      heap_(heap),
      visitor_(visitor),
      stack_visitor_(stack_visitor),
      conservative_visitor_(conservative_visitor),
      marking_worklist_(marking_worklist, task_id),
      not_fully_constructed_worklist_(not_fully_constructed_worklist, task_id),
      weak_callback_worklist_(weak_callback_worklist, task_id) {}

void MarkingVisitor::AccountMarkedBytes(const HeapObjectHeader& header) {
  marked_bytes_ +=
      header.IsLargeObject()
          ? reinterpret_cast<const LargePage*>(BasePage::FromPayload(&header))
                ->PayloadSize()
          : header.GetSize();
}

void MarkingVisitor::VisitImpl(const void* object, TraceDescriptor desc) {
  DCHECK_NOT_NULL(object);
  if (desc.base_object_payload ==
      cppgc::GarbageCollectedMixin::kNotFullyConstructedObject) {
    // This means that the objects are not-yet-fully-constructed. See comments
    // on GarbageCollectedMixin for how those objects are handled.
    not_fully_constructed_worklist_.Push(object);
    return;
  }
  MarkHeader(&HeapObjectHeader::FromPayload(
                 const_cast<void*>(desc.base_object_payload)),
             desc);
}

void MarkingVisitor::VisitWeakImpl(const void* object, TraceDescriptor desc,
                                   WeakCallback weak_callback,
                                   const void* weak_member) {
  // Filter out already marked values. The write barrier for WeakMember
  // ensures that any newly set value after this point is kept alive and does
  // not require the callback.
  if (desc.base_object_payload !=
          cppgc::GarbageCollectedMixin::kNotFullyConstructedObject &&
      HeapObjectHeader::FromPayload(desc.base_object_payload)
          .IsMarked<HeapObjectHeader::AccessMode::kAtomic>())
    return;
  RegisterWeakCallbackImpl(weak_callback, weak_member);
}

void MarkingVisitor::VisitRootImpl(const void* object, TraceDescriptor desc) {
  VisitImpl(object, desc);
}

void MarkingVisitor::VisitWeakRootImpl(const void* object, TraceDescriptor desc,
                                       WeakCallback weak_callback,
                                       const void* weak_root) {
  if (desc.base_object_payload ==
      cppgc::GarbageCollectedMixin::kNotFullyConstructedObject) {
    // This method is only called at the end of marking. If the object is in
    // construction, then it should be reachable from the stack.
    return;
  }
  // Since weak roots are only traced at the end of marking, we can execute
  // the callback instead of registering it.
  weak_callback(LivenessBrokerFactory::Create(), weak_root);
}

void MarkingVisitor::VisitConservativelyImpl(
    HeapObjectHeader& header,
    ConservativeTracingVisitor::TraceConservativelyCallback callback) {
  MarkHeaderNoTracing(&header);
  callback(&conservative_visitor_, header);
  AccountMarkedBytes(header);
}

void MarkingVisitor::MarkHeader(HeapObjectHeader* header,
                                TraceDescriptor desc) {
  DCHECK(header);
  DCHECK_NOT_NULL(desc.callback);

  if (header->IsInConstruction<HeapObjectHeader::AccessMode::kNonAtomic>()) {
    not_fully_constructed_worklist_.Push(header->Payload());
  } else if (MarkHeaderNoTracing(header)) {
    marking_worklist_.Push(desc);
  }
}

bool MarkingVisitor::MarkHeaderNoTracing(HeapObjectHeader* header) {
  DCHECK(header);
  // A GC should only mark the objects that belong in its heap.
  DCHECK_EQ(&heap_, BasePage::FromPayload(header)->heap());
  // Never mark free space objects. This would e.g. hint to marking a promptly
  // freed backing store.
  DCHECK(!header->IsFree());

  return header->TryMarkAtomic();
}

void MarkingVisitor::RegisterWeakCallbackImpl(WeakCallback callback,
                                              const void* object) {
  weak_callback_worklist_.Push({callback, object});
}

void MarkingVisitor::DynamicallyMarkAddress(ConstAddress address) {
  HeapObjectHeader& header =
      BasePage::FromPayload(address)->ObjectHeaderFromInnerAddress(
          const_cast<Address>(address));
  // DCHECK(!IsInConstruction(header));
  DCHECK(!header.IsInConstruction<HeapObjectHeader::AccessMode::kNonAtomic>());
  if (MarkHeaderNoTracing(&header)) {
    marking_worklist_.Push(
        {reinterpret_cast<void*>(header.Payload()),
         GlobalGCInfoTable::GCInfoFromIndex(header.GetGCInfoIndex()).trace});
  }
}

void MarkingVisitor::MarkObject(HeapObjectHeader& header) {
  MarkHeader(
      &header,
      {header.Payload(),
       GlobalGCInfoTable::GCInfoFromIndex(header.GetGCInfoIndex()).trace});
}

MutatorThreadMarkingVisitor::MutatorThreadMarkingVisitor(Marker* marker)
    : MarkingVisitorBase<cppgc::Visitor>(
          marker->heap(), marker->marking_worklist(),
          marker->not_fully_constructed_worklist(),
          marker->weak_callback_worklist(), Marker::kMutatorThreadId) {}

// static
bool MutatorThreadMarkingVisitor::IsInConstruction(
    const HeapObjectHeader& header) {
  return header.IsInConstruction<HeapObjectHeader::AccessMode::kNonAtomic>();
}

}  // namespace internal
}  // namespace cppgc
