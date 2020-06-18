// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_VISITOR_H_
#define V8_HEAP_CPPGC_VISITOR_H_

#include <type_traits>
#include <utility>

#include "include/cppgc/persistent.h"
#include "include/cppgc/visitor.h"
#include "src/heap/cppgc/heap-object-header.h"

namespace cppgc {
namespace internal {

class HeapBase;
class HeapObjectHeader;
class PageBackend;

template <template <typename...> class C, typename... Ts>
std::true_type is_base_of_template_impl(const C<Ts...>*);

template <template <typename...> class C>
std::false_type is_base_of_template_impl(...);

template <typename T, template <typename...> class C>
using is_base_of_template =
    decltype(is_base_of_template_impl<C>(std::declval<T*>()));

class VisitorFactory {
 public:
  static cppgc::Visitor::Key CreateKey() { return cppgc::Visitor::Key(); }
};

// Visitor that additionally allows for conservative tracing. Delegates to the
// main visitor for fully constructed objects. Treats in-construction objects
// conservatively.
class ConservativeTracingVisitor {
 public:
  using TraceConservativelyCallback = void(ConservativeTracingVisitor*,
                                           const HeapObjectHeader&);

  ConservativeTracingVisitor(cppgc::Visitor&, HeapBase&);

  void TraceConservativelyIfNeeded(const void*);

 protected:
  virtual void VisitConservatively(HeapObjectHeader&,
                                   TraceConservativelyCallback) {}

  HeapBase& heap_;
  PageBackend& page_backend_;
  cppgc::Visitor& main_visitor_;
};

// Internal visitor base class that provides:
// - Public visitor interface depending on BaseVisitor;
// - *ForTesting helpers;
template <typename BaseVisitor>
class BasicVisitor : public BaseVisitor {
  static_assert(std::is_base_of<cppgc::Visitor, BaseVisitor>::value,
                "BaseVisitor must inherit transitively from cppgc::Visitor");

 public:
  using BaseVisitor::Trace;
  using BaseVisitor::TraceRoot;

  BasicVisitor() : BaseVisitor(VisitorFactory::CreateKey()) {}

  template <typename T>
  void TraceRootForTesting(const Persistent<T>& p, const SourceLocation& loc) {
    TraceRoot(p, loc);
  }

  template <typename T>
  void TraceRootForTesting(const WeakPersistent<T>& p,
                           const SourceLocation& loc) {
    TraceRoot(p, loc);
  }
};

// In addition to BasicVisitor provides:
// - Conservative tracing interface;
template <typename BaseVisitor>
class BasicVisitorWithConservativeStackHandling
    : public BasicVisitor<BaseVisitor>,
      public ConservativeTracingVisitor {
 public:
  explicit BasicVisitorWithConservativeStackHandling(
      HeapBase& heap)  // NOLINT(runtime/references)
      : ConservativeTracingVisitor(*this, heap) {}
};

template <typename BaseVisitor, typename Delegate>
class WithVisitorImpl : public BaseVisitor, public Delegate {
  static_assert(
      is_base_of_template<BaseVisitor, BasicVisitor>::value,
      "BaseVisitor must inherit transitively cppgc::internal::BasicVisitor");

 protected:
  template <typename... Args>
  explicit WithVisitorImpl(HeapBase& heap,  // NOLINT(runtime/references)
                           Args&&... args)
      : BaseVisitor(heap), Delegate(std::forward<Args>(args)...) {}

  void Visit(const void* object, TraceDescriptor desc) final {
    Delegate::VisitImpl(object, desc);
  }
  void VisitWeak(const void* object, TraceDescriptor desc,
                 WeakCallback callback, const void* weak_member) final {
    Delegate::VisitWeakImpl(object, desc, callback, weak_member);
  }
  void VisitRoot(const void* object, TraceDescriptor desc) final {
    Delegate::VisitRootImpl(object, desc);
  }
  void VisitWeakRoot(const void* object, TraceDescriptor desc,
                     WeakCallback callback, const void* weak_persistent) final {
    Delegate::VisitWeakRootImpl(object, desc, callback, weak_persistent);
  }

  void VisitConservatively(
      HeapObjectHeader& header,  // NOLINT(runtime/references)
      ConservativeTracingVisitor::TraceConservativelyCallback callback) final {
    Delegate::VisitConservativelyImpl(header, callback);
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_VISITOR_H_
