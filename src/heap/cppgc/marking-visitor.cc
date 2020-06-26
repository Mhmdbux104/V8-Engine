// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marking-visitor.h"

#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marking-inl.h"

namespace cppgc {
namespace internal {

MarkingVisitor::MarkingVisitor(HeapBase& heap, Marking& marking)
    : marking_(marking) {}

void MarkingVisitor::Visit(const void* object, TraceDescriptor desc) {
  marking_.MarkAndPush(object, desc);
}

void MarkingVisitor::VisitWeak(const void* object, TraceDescriptor desc,
                               WeakCallback weak_callback,
                               const void* weak_member) {
  marking_.RegisterWeakReferenceIfNeeded(object, desc, weak_callback,
                                         weak_member);
}

void MarkingVisitor::VisitRoot(const void* object, TraceDescriptor desc) {
  Visit(object, desc);
}

void MarkingVisitor::VisitWeakRoot(const void* object, TraceDescriptor desc,
                                   WeakCallback weak_callback,
                                   const void* weak_root) {
  marking_.InvokeWeakRootsCallbackIfNeeded(object, desc, weak_callback,
                                           weak_root);
}

void MarkingVisitor::RegisterWeakCallback(WeakCallback callback,
                                          const void* object) {
  marking_.RegisterWeakCallback(callback, object);
}

ConservativeMarkingVisitor::ConservativeMarkingVisitor(HeapBase& heap,
                                                       Marking& marking,
                                                       cppgc::Visitor& visitor)
    : ConservativeTracingVisitor(heap, *heap.page_backend(), visitor),
      marking_(marking) {}

void ConservativeMarkingVisitor::VisitConservatively(
    HeapObjectHeader& header, TraceConservativelyCallback callback) {
  marking_.MarkNoPush(header);
  callback(this, header);
  marking_.AccountMarkedBytes(header);
}

void ConservativeMarkingVisitor::VisitPointer(const void* address) {
  TraceConservativelyIfNeeded(address);
}

MutatorThreadMarkingVisitor::MutatorThreadMarkingVisitor(Marker* marker)
    : MarkingVisitor(marker->heap(), marker->marking_data().marking()) {}

}  // namespace internal
}  // namespace cppgc
