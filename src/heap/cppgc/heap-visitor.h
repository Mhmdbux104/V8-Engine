// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_VISITOR_H_
#define V8_HEAP_CPPGC_HEAP_VISITOR_H_

#include "src/heap/cppgc/heap-arena.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {

// Visitor for heap, which also implements the accept (traverse) interface.
// Implements preorder traversal of the heap. The order of traversal is defined.
// Implemented as a CRTP visitor to avoid virtual calls and support better
// inlining.
template <typename Derived>
class HeapVisitor {
 public:
  void Traverse(RawHeap* heap) {
    if (VisitHeapImpl(heap)) return;
    for (auto& arena : *heap) {
      Traverse(arena.get());
    }
  }

  void Traverse(BaseArena* arena) {
    const bool is_stopped =
        arena->IsLarge()
            ? VisitLargePageArenaImpl(static_cast<LargePageArena*>(arena))
            : VisitNormalPageArenaImpl(static_cast<NormalPageArena*>(arena));
    if (is_stopped) return;
    for (auto* page : *arena) {
      Traverse(page);
    }
  }

  void Traverse(BasePage* page) {
    if (page->IsLarge()) {
      auto* large_page = static_cast<LargePage*>(page);
      if (VisitLargePageImpl(large_page)) return;
      VisitHeapObjectHeaderImpl(large_page->ObjectHeader());
    } else {
      auto* normal_page = static_cast<NormalPage*>(page);
      if (VisitNormalPageImpl(normal_page)) return;
      for (auto& header : *normal_page) {
        VisitHeapObjectHeaderImpl(&header);
      }
    }
  }

 protected:
  // Visitor functions return true if no deeper processing is required.
  // Users are supposed to override functions that need special treatment.
  bool VisitHeap(RawHeap*) { return false; }
  bool VisitNormalPageArena(NormalPageArena*) { return false; }
  bool VisitLargePageArena(LargePageArena*) { return false; }
  bool VisitNormalPage(NormalPage*) { return false; }
  bool VisitLargePage(LargePage*) { return false; }
  bool VisitHeapObjectHeader(HeapObjectHeader*) { return false; }

 private:
  Derived& ToDerived() { return static_cast<Derived&>(*this); }

  bool VisitHeapImpl(RawHeap* heap) { return ToDerived().VisitHeap(heap); }
  bool VisitNormalPageArenaImpl(NormalPageArena* arena) {
    return ToDerived().VisitNormalPageArena(arena);
  }
  bool VisitLargePageArenaImpl(LargePageArena* arena) {
    return ToDerived().VisitLargePageArena(arena);
  }
  bool VisitNormalPageImpl(NormalPage* page) {
    return ToDerived().VisitNormalPage(page);
  }
  bool VisitLargePageImpl(LargePage* page) {
    return ToDerived().VisitLargePage(page);
  }
  bool VisitHeapObjectHeaderImpl(HeapObjectHeader* hoh) {
    return ToDerived().VisitHeapObjectHeader(hoh);
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_VISITOR_H_
