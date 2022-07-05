// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_
#define V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_

#include "src/heap/base/stack.h"
#include "src/heap/memory-chunk.h"

namespace v8 {
namespace internal {

class ConservativeStackVisitor : public ::heap::base::StackVisitor {
 public:
  ConservativeStackVisitor(Isolate* isolate, RootVisitor* delegate);

  void VisitPointer(const void* pointer) final;

 private:
  bool CheckPage(Address address, MemoryChunk* page);

  void VisitConservativelyIfPointer(const void* pointer);

  Isolate* isolate_ = nullptr;
  RootVisitor* delegate_ = nullptr;
};

class InnerPointerBenchmarkingVisitor : public RootVisitor {
 public:
  enum class Algorithm { NONE, OSB, MB, BOTH };
  enum class InnerMode { START, END };

  InnerPointerBenchmarkingVisitor(Heap* heap, Algorithm algorithm,
                                  InnerMode mode);

  void VisitRootPointers(Root root, const char* description,
                         FullObjectSlot start, FullObjectSlot end) final;

  int counter_handles() const { return counter_handles_; }
  int counter_heap_objects() const { return counter_heap_objects_; }
  int counter_read_only() const { return counter_read_only_; }
  int counter_large_objects() const { return counter_large_objects_; }
  int counter_different_heap() const { return counter_different_heap_; }
  int counter_ipr() const { return counter_ipr_; }

 private:
  const bool is_shared_heap_;
  const Algorithm algorithm_;
  const InnerMode mode_;
  int counter_handles_;
  int counter_heap_objects_;
  int counter_read_only_;
  int counter_large_objects_;
  int counter_different_heap_;
  int counter_ipr_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CONSERVATIVE_STACK_VISITOR_H_
