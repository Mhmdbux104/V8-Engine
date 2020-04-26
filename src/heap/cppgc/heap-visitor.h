// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_VISITOR_H_
#define V8_HEAP_CPPGC_HEAP_VISITOR_H_

#include "src/base/macros.h"
#include "src/heap/cppgc/heap-arena.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {

// Visitor for heap, which also implements the accept (traverse) interface.
// Implements preorder traversal of the heap. The order of traversal is defined.
class V8_EXPORT_PRIVATE HeapVisitor {
 public:
  virtual ~HeapVisitor() = default;

  void Traverse(RawHeap* heap) {
    if (Visit(heap)) return;
    for (auto& arena : *heap) {
      Traverse(arena.get());
    }
  }

  void Traverse(BaseArena* arena) {
    const bool is_stopped = arena->IsLarge()
                                ? Visit(static_cast<LargePageArena*>(arena))
                                : Visit(static_cast<NormalPageArena*>(arena));
    if (is_stopped) return;
    for (auto* page : *arena) {
      Traverse(page);
    }
  }

  void Traverse(BasePage* page) {
    if (page->IsLarge()) {
      auto* large_page = static_cast<LargePage*>(page);
      if (Visit(large_page)) return;
      Visit(large_page->ObjectHeader());
    } else {
      auto* normal_page = static_cast<NormalPage*>(page);
      if (Visit(normal_page)) return;
      for (auto& header : *normal_page) {
        Visit(&header);
      }
    }
  }

 protected:
  // Visitor functions return true if no deeper processing is required.
  virtual bool Visit(RawHeap*) { return false; }
  virtual bool Visit(NormalPageArena*) { return false; }
  virtual bool Visit(LargePageArena*) { return false; }
  virtual bool Visit(NormalPage*) { return false; }
  virtual bool Visit(LargePage*) { return false; }
  virtual bool Visit(HeapObjectHeader*) { return false; }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_VISITOR_H_
