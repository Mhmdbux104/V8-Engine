// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_CPPGC_H_
#define INCLUDE_V8_CPPGC_H_

#include "cppgc/visitor.h"
#include "v8.h"  // NOLINT(build/include_directory)

namespace cppgc {
namespace internal {

template <typename T>
struct ExtendedVisitorTrait;

}  // namespace internal
}  // namespace cppgc

namespace v8 {

template <typename T>
class JSMember {};

class JSVisitor : public cppgc::Visitor {
 public:
  explicit JSVisitor(cppgc::Visitor::Key key) : cppgc::Visitor(key) {}

 protected:
  using cppgc::Visitor::Visit;
  virtual void Visit(const JSMember<v8::Value>&) {}

  template <typename T>
  friend struct cppgc::internal::ExtendedVisitorTrait;
};

}  // namespace v8

namespace cppgc {
namespace internal {

template <typename T>
struct ExtendedVisitorTrait<v8::JSMember<T>> {
  static void Trace(Visitor* v, const v8::JSMember<T>& ref) {
    static_cast<v8::JSVisitor*>(v)->Visit(ref);
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_V8_CPPGC_H_
