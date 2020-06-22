// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MARKING_VISITOR_H_
#define V8_HEAP_CPPGC_MARKING_VISITOR_H_

#include "include/cppgc/source-location.h"
#include "include/cppgc/trace-trait.h"
#include "include/cppgc/visitor.h"
#include "include/v8config.h"
#include "src/base/macros.h"
#include "src/heap/base/stack.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marker.h"
#include "src/heap/cppgc/visitor.h"

namespace cppgc {
namespace internal {

class BasePage;
class HeapObjectHeader;

class V8_EXPORT_PRIVATE MarkingVisitor {
 public:
  MarkingVisitor(cppgc::Visitor&, heap::base::StackVisitor&,
                 ConservativeTracingVisitor&, HeapBase&,
                 Marker::MarkingWorklist*, Marker::NotFullyConstructedWorklist*,
                 Marker::WeakCallbackWorklist*, int);
  virtual ~MarkingVisitor() = default;

  void DynamicallyMarkAddress(ConstAddress);
  void MarkObject(HeapObjectHeader&);

  void AccountMarkedBytes(const HeapObjectHeader&);
  size_t marked_bytes() const { return marked_bytes_; }

  cppgc::Visitor& visitor() const { return visitor_; }
  heap::base::StackVisitor& stack_visitor() const { return stack_visitor_; }
  ConservativeTracingVisitor& conservative_tracing_visitor() const {
    return conservative_visitor_;
  }

 protected:
  void VisitImpl(const void*, TraceDescriptor);
  void VisitWeakImpl(const void*, TraceDescriptor, WeakCallback, const void*);
  void VisitRootImpl(const void*, TraceDescriptor);
  void VisitWeakRootImpl(const void*, TraceDescriptor, WeakCallback,
                         const void*);
  void RegisterWeakCallbackImpl(WeakCallback, const void*);
  void VisitConservativelyImpl(
      HeapObjectHeader&,
      ConservativeTracingVisitor::TraceConservativelyCallback);

 private:
  void MarkHeader(HeapObjectHeader*, TraceDescriptor);
  bool MarkHeaderNoTracing(HeapObjectHeader*);

  HeapBase& heap_;
  cppgc::Visitor& visitor_;
  heap::base::StackVisitor& stack_visitor_;
  ConservativeTracingVisitor& conservative_visitor_;
  Marker::MarkingWorklist::View marking_worklist_;
  Marker::NotFullyConstructedWorklist::View not_fully_constructed_worklist_;
  Marker::WeakCallbackWorklist::View weak_callback_worklist_;

  size_t marked_bytes_ = 0;
};

template <typename BaseVisitor>
class MarkingVisitorBase : public VisitorBase<BaseVisitor>,
                           public MarkingVisitor,
                           public heap::base::StackVisitor {
 public:
  MarkingVisitorBase(
      HeapBase& heap, Marker::MarkingWorklist* marking_worklist,
      Marker::NotFullyConstructedWorklist* not_fully_constructed_worklist,
      Marker::WeakCallbackWorklist* weak_callback_worklist, int task_id)
      : VisitorBase<BaseVisitor>(heap, *heap.page_backend()),
        MarkingVisitor(*this, *this, *this, heap, marking_worklist,
                       not_fully_constructed_worklist, weak_callback_worklist,
                       task_id) {}
  ~MarkingVisitorBase() override = default;

  MarkingVisitorBase(const MarkingVisitorBase&) = delete;
  MarkingVisitorBase& operator=(const MarkingVisitorBase&) = delete;

  MarkingVisitor& AsMarkingVisitor() const { return *this; }

 protected:
  void Visit(const void* object, TraceDescriptor desc) final {
    VisitImpl(object, desc);
  }

  void RegisterWeakCallback(WeakCallback callback,
                            const void* parameter) final {
    RegisterWeakCallbackImpl(callback, parameter);
  }

  void VisitWeak(const void* object, TraceDescriptor strong_desc,
                 WeakCallback callback, const void* parameter) final {
    VisitWeakImpl(object, strong_desc, callback, parameter);
  }

  void VisitRoot(const void* object, TraceDescriptor desc) final {
    VisitRootImpl(object, desc);
  }

  void VisitWeakRoot(const void* object, TraceDescriptor desc,
                     WeakCallback callback, const void* weak_root) final {
    VisitWeakRootImpl(object, desc, callback, weak_root);
  }

  void VisitConservatively(
      HeapObjectHeader& header,
      ConservativeTracingVisitor::TraceConservativelyCallback callback) final {
    VisitConservativelyImpl(header, callback);
  }

  void VisitPointer(const void* address) final {
    this->TraceConservativelyIfNeeded(address);
  }
};

class V8_EXPORT_PRIVATE MutatorThreadMarkingVisitor
    : public MarkingVisitorBase<cppgc::Visitor> {
 public:
  static bool IsInConstruction(const HeapObjectHeader&);

  explicit MutatorThreadMarkingVisitor(Marker*);
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MARKING_VISITOR_H_
