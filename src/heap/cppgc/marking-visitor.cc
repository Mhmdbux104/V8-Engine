// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marking-visitor.h"

#include "include/cppgc/garbage-collected.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/liveness-broker.h"
#include "src/heap/cppgc/marking.h"

namespace cppgc {
namespace internal {

MarkingVisitor::MarkingVisitor(HeapBase& heap, Marking& marking)
    : ConservativeTracingVisitor(heap, *heap.page_backend()),
      marking_(marking) {}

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

void MarkingVisitor::VisitPointer(const void* address) {
  TraceConservativelyIfNeeded(address);
}

void MarkingVisitor::VisitConservatively(HeapObjectHeader& header,
                                         TraceConservativelyCallback callback) {
  marking_.MarkNoPush(header);
  callback(this, header);
  marking_.AccountMarkedBytes(header);
}

void MarkingVisitor::RegisterWeakCallback(WeakCallback callback,
                                          const void* object) {
  marking_.RegisterWeakCallback(callback, object);
}

MutatorThreadMarkingVisitor::MutatorThreadMarkingVisitor(Marker* marker)
    : MarkingVisitor(marker->heap(), marker->marking()) {}

}  // namespace internal
}  // namespace cppgc
