// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marking-visitor.h"

#include "include/cppgc/garbage-collected.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-page-inl.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marking-inl.h"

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
    : MarkingVisitor(marker->heap(), *marker->mutator_marking_.get()) {}

}  // namespace internal
}  // namespace cppgc
