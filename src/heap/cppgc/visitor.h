// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_VISITOR_H_
#define V8_HEAP_CPPGC_VISITOR_H_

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

// Visitor for conservative tracing of objects.
class V8_EXPORT_PRIVATE ConservativeTracingVisitor {
 public:
  using TraceConservativelyCallback = void(ConservativeTracingVisitor*,
                                           const HeapObjectHeader&);

  ConservativeTracingVisitor(cppgc::Visitor& main_visitor, HeapBase&,
                             PageBackend&);

  ConservativeTracingVisitor(const ConservativeTracingVisitor&) = delete;
  ConservativeTracingVisitor& operator=(const ConservativeTracingVisitor&) =
      delete;

  void TraceConservativelyIfNeeded(const void*);

 protected:
  virtual void VisitConservatively(HeapObjectHeader&,
                                   TraceConservativelyCallback) {}

  cppgc::Visitor& main_visitor_;
  HeapBase& heap_;
  PageBackend& page_backend_;
};

// Base class visitor that inherits from a public visitor and adds
// infrastructure to conservatively trace objects.
template <typename BaseVisitor>
class VisitorBase : public BaseVisitor, public ConservativeTracingVisitor {
  static_assert(std::is_base_of<cppgc::Visitor, BaseVisitor>::value,
                "BaseVisitor must inherit transitively from cppgc::Visitor");

 public:
  VisitorBase(HeapBase& heap, PageBackend& page_backend)
      : BaseVisitor(VisitorFactory::CreateKey()),
        ConservativeTracingVisitor(*this, heap, page_backend) {}

  VisitorBase(const VisitorBase&) = delete;
  VisitorBase& operator=(const VisitorBase&) = delete;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_VISITOR_H_
