// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/conservative-stack-visitor.h"

#include "src/heap/large-spaces.h"
#include "src/heap/paged-spaces-inl.h"
#include "src/heap/paged-spaces.h"

namespace v8 {
namespace internal {

ConservativeStackVisitor::ConservativeStackVisitor(Isolate* isolate,
                                                   RootVisitor* delegate)
    : isolate_(isolate), delegate_(delegate) {}

void ConservativeStackVisitor::VisitPointer(const void* pointer) {
  VisitConservativelyIfPointer(pointer);
}

bool ConservativeStackVisitor::CheckPage(Address address, MemoryChunk* page) {
  if (address < page->area_start() || address >= page->area_end()) return false;

  Address base_ptr;
#ifdef V8_ENABLE_INNER_POINTER_RESOLUTION_OSB
  base_ptr = page->object_start_bitmap()->FindBasePtr(address);
#elif V8_ENABLE_INNER_POINTER_RESOLUTION_MB
  base_ptr = MarkCompactCollector::FindBasePtrForMarking(address);
#else
#error "Some inner pointer resolution mechanism is needed"
#endif  // V8_ENABLE_INNER_POINTER_RESOLUTION_(OSB|MB)

  if (base_ptr == kNullAddress) return false;

  // At this point, base_ptr *must* refer to the valid object. We check if
  // |address| resides inside the object or beyond it in unused memory.
  HeapObject obj = HeapObject::FromAddress(base_ptr);
  Address obj_end = obj.address() + obj.Size();

  if (address >= obj_end) {
    // |address| points to unused memory.
    return false;
  }

  Object root = obj;
  delegate_->VisitRootPointer(Root::kHandleScope, nullptr,
                              FullObjectSlot(&root));
  // Check that the delegate visitor did not modify the root slot.
  DCHECK_EQ(root, obj);
  return true;
}

void ConservativeStackVisitor::VisitConservativelyIfPointer(
    const void* pointer) {
  auto address = reinterpret_cast<Address>(pointer);
  // TODO(v8:12851): Let's figure out what this meant to do...
  // This condition is always true, as the LAB invariant requires
  // start <= top <= limit
#if 0
  if (address > isolate_->heap()->old_space()->top() ||
      address < isolate_->heap()->old_space()->limit()) {
    return;
  }
#endif

  for (Page* page : *isolate_->heap()->old_space()) {
    if (CheckPage(address, page)) {
      return;
    }
  }

  for (LargePage* page : *isolate_->heap()->lo_space()) {
    if (address >= page->area_start() && address < page->area_end()) {
      Object ptr = page->GetObject();
      FullObjectSlot root = FullObjectSlot(&ptr);
      delegate_->VisitRootPointer(Root::kHandleScope, nullptr, root);
      DCHECK(root == FullObjectSlot(&ptr));
      return;
    }
  }
}

InnerPointerBenchmarkingVisitor::InnerPointerBenchmarkingVisitor(
    Heap* heap, Algorithm algorithm, InnerMode mode)
    : is_shared_heap_(heap->IsShared()),
      algorithm_(algorithm),
      mode_(mode),
      counter_handles_(0),
      counter_heap_objects_(0),
      counter_read_only_(0),
      counter_large_objects_(0),
      counter_different_heap_(0),
      counter_ipr_(0) {}

void InnerPointerBenchmarkingVisitor::VisitRootPointers(Root root,
                                                        const char* description,
                                                        FullObjectSlot start,
                                                        FullObjectSlot end) {
  PtrComprCageBase cage_base =
      GetPtrComprCageBaseFromOnHeapAddress(start.address());
  for (FullObjectSlot slot = start; slot < end; ++slot) {
    ++counter_handles_;
    Object object = slot.load(cage_base);
    HeapObject heap_object;
    if (object.GetHeapObject(&heap_object)) {
      ++counter_heap_objects_;
      BasicMemoryChunk* chunk = BasicMemoryChunk::FromHeapObject(heap_object);
      // Skip objects in read-only space.
      if (chunk->InReadOnlySpace()) {
        ++counter_read_only_;
        continue;
      }
      // Skip objects in large pages.
      if (chunk->IsLargePage()) {
        ++counter_large_objects_;
        continue;
      }
      // Skip objects in a different heap.
      if (is_shared_heap_ != chunk->InSharedHeap()) {
        ++counter_different_heap_;
        continue;
      }
      // Find the page.
      ++counter_ipr_;
      Page* page = static_cast<Page*>(chunk);
      // We assume that the marking phase in under way.
      DCHECK_NOT_NULL(page->heap()->mark_compact_collector());
      DCHECK(page->heap()->mark_compact_collector()->in_use());
      // Find the maybe inner pointer to resolve.
      Address ptr = heap_object.address();
      if (mode_ == InnerMode::END) {
        PtrComprCageBase isolate_cage_base{page->heap()->isolate()};
        ptr += heap_object.Size(isolate_cage_base) - 1;
      }
      // Use some inner-pointer resolution mechanism.
#ifdef V8_ENABLE_INNER_POINTER_RESOLUTION_OSB
      if (algorithm_ == Algorithm::OSB || algorithm_ == Algorithm::BOTH) {
        Address base_ptr = page->object_start_bitmap()->FindBasePtr(ptr);
        CHECK_EQ(heap_object.address(), base_ptr);
      }
#endif  // V8_ENABLE_INNER_POINTER_RESOLUTION_OSB
#ifdef V8_ENABLE_INNER_POINTER_RESOLUTION_MB
      if (algorithm_ == Algorithm::MB || algorithm_ == Algorithm::BOTH) {
        Address base_ptr = MarkCompactCollector::FindBasePtrForMarking(ptr);
        CHECK_IMPLIES(base_ptr != kNullAddress,
                      heap_object.address() == base_ptr);
        CHECK_IMPLIES(base_ptr == kNullAddress,
                      page->heap()
                          ->mark_compact_collector()
                          ->marking_state()
                          ->IsBlackOrGrey(heap_object));
      }
#endif  // V8_ENABLE_INNER_POINTER_RESOLUTION_MB
      USE(ptr);
    }
  }
}

}  // namespace internal
}  // namespace v8
