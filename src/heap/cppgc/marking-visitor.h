// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MARKING_VISITOR_H_
#define V8_HEAP_CPPGC_MARKING_VISITOR_H_

#include "include/cppgc/source-location.h"
#include "include/cppgc/trace-trait.h"
#include "include/v8config.h"
#include "src/base/macros.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marker.h"
#include "src/heap/cppgc/stack.h"
#include "src/heap/cppgc/visitor.h"

namespace cppgc {
namespace internal {

class BasePage;
class HeapObjectHeader;

// Mixin for providing marking visitation for on-heap as well as on-stack
// objects.
class MarkingVisitorImpl : public StackVisitor {
 public:
  static bool IsInConstruction(const HeapObjectHeader&);

  MarkingVisitorImpl(HeapBase&, ConservativeTracingVisitor&,
                     Marker::MarkingWorklist*,
                     Marker::NotFullyConstructedWorklist*,
                     Marker::WeakCallbackWorklist*, int);
  virtual ~MarkingVisitorImpl() = default;

  void FlushWorklists();

  void DynamicallyMarkAddress(ConstAddress);
  void MarkObject(HeapObjectHeader&);

  void AccountMarkedBytes(const HeapObjectHeader&);
  size_t marked_bytes() const { return marked_bytes_; }

 protected:
  void VisitImpl(const void*, TraceDescriptor);
  void VisitWeakImpl(const void*, TraceDescriptor, WeakCallback, const void*);
  void VisitRootImpl(const void*, TraceDescriptor);
  void VisitWeakRootImpl(const void*, TraceDescriptor, WeakCallback,
                         const void*);
  void VisitConservativelyImpl(
      HeapObjectHeader&,
      ConservativeTracingVisitor::TraceConservativelyCallback);
  void RegisterWeakCallbackImpl(WeakCallback, const void*);

  // StackMarker interface.
  void VisitPointer(const void*) override;

 private:
  void MarkHeader(HeapObjectHeader*, TraceDescriptor);
  bool MarkHeaderNoTracing(HeapObjectHeader*);

  Marker::MarkingWorklist::View marking_worklist_;
  Marker::NotFullyConstructedWorklist::View not_fully_constructed_worklist_;
  Marker::WeakCallbackWorklist::View weak_callback_worklist_;

  ConservativeTracingVisitor& conservative_visitor_;
  size_t marked_bytes_ = 0;
};

class V8_EXPORT_PRIVATE MutatorThreadMarkingVisitor
    : public WithVisitorImpl<
          BasicVisitorWithConservativeStackHandling<cppgc::Visitor>,
          MarkingVisitorImpl> {
 public:
  using MarkingVisitor =
      WithVisitorImpl<BasicVisitorWithConservativeStackHandling<cppgc::Visitor>,
                      MarkingVisitorImpl>;
  explicit MutatorThreadMarkingVisitor(Marker*);
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MARKING_VISITOR_H_
