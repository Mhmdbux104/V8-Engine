// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_
#define V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_

#include "include/v8-internal.h"
#include "src/common/globals.h"
#include "src/heap/base/stack.h"

namespace v8 {
namespace internal {

class RootVisitor;

class V8_EXPORT_PRIVATE ConservativeStackVisitor
    : public ::heap::base::StackVisitor {
 public:
  // The GarbageCollector parameter is only used to determine which stack
  // pointers to follow. For MARK_COMPACTOR all pointers are followed, whereas
  // for young generation collectors only pointers to objects in the young
  // generation are followed.
  ConservativeStackVisitor(
      Isolate* isolate, RootVisitor* delegate,
      GarbageCollector collector = GarbageCollector::MARK_COMPACTOR);

  void VisitPointer(const void* pointer) final;

 private:
  void VisitConservativelyIfPointer(Address address);

  Isolate* isolate_ = nullptr;
  RootVisitor* delegate_ = nullptr;
  GarbageCollector collector_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_
