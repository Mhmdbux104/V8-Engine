

// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc-js/unified-heap-marking-verifier.h"

#include "include/v8-cppgc.h"
#include "src/handles/traced-handles.h"
#include "src/heap/cppgc/marking-verifier.h"
#include "src/heap/large-page.h"
#include "src/heap/marking-state-inl.h"
#include "src/heap/memory-chunk.h"
#include "src/heap/paged-spaces.h"
#include "src/objects/heap-object.h"

namespace v8 {
namespace internal {

namespace {

class UnifiedHeapVerificationVisitor final : public JSVisitor {
 public:
  explicit UnifiedHeapVerificationVisitor(UnifiedHeapVerificationState& state)
      : JSVisitor(cppgc::internal::VisitorFactory::CreateKey()),
        state_(state) {}

  void Visit(const void*, cppgc::TraceDescriptor desc) final {
    state_.VerifyMarked(desc.base_object_payload);
  }

  void VisitWeak(const void*, cppgc::TraceDescriptor desc, cppgc::WeakCallback,
                 const void*) final {
    // Weak objects should have been cleared at this point. As a consequence,
    // all objects found through weak references have to point to live objects
    // at this point.
    state_.VerifyMarked(desc.base_object_payload);
  }

  void VisitWeakContainer(const void* object, cppgc::TraceDescriptor,
                          cppgc::TraceDescriptor weak_desc, cppgc::WeakCallback,
                          const void*) final {
    if (!object) return;

    // Contents of weak containers are found themselves through page iteration
    // and are treated strongly, similar to how they are treated strongly when
    // found through stack scanning. The verification here only makes sure that
    // the container itself is properly marked.
    state_.VerifyMarked(weak_desc.base_object_payload);
  }

  void Visit(const TracedReferenceBase& ref) final {
    state_.VerifyMarkedTracedReference(ref);
  }

 private:
  UnifiedHeapVerificationState& state_;
};

bool ShouldHaveMarkedObject(Heap* heap, Tagged<HeapObject> object) {
  // Keep up-to-date with MarkCompactCollector::ShouldMarkObject.
  if (object.InReadOnlySpace()) return false;
  if (V8_LIKELY(!heap->isolate()->has_shared_space())) return true;
  if (heap->isolate()->is_shared_space_isolate()) return true;
  return !object.InAnySharedSpace();
}

bool IsObjectStart(const MemoryChunk* chunk, const Tagged<HeapObject> object) {
  if (chunk->IsLargePage()) {
    CHECK_EQ(static_cast<const LargePage*>(chunk)->GetObject().address(),
             object.address());
    return true;
  }
  const Page* page = static_cast<const Page*>(chunk);
  for (auto obj : HeapObjectRange(page)) {
    if (object->address() == obj->address()) return true;
    if (object->address() < obj->address()) return false;
    DCHECK_GT(object->address(), obj->address());
  }
  return false;
}
}  // namespace

class BasicTracedReferenceExtractor final {
 public:
  static Address* GetObjectSlotForMarking(const TracedReferenceBase& ref) {
    return const_cast<Address*>(
        reinterpret_cast<const Address*>(ref.GetSlotThreadSafe()));
  }
};

void UnifiedHeapVerificationState::VerifyMarkedTracedReference(
    const TracedReferenceBase& ref) const {
  if (!heap_) {
    // We cannot check if v8 objects are marked without a heap.
    return;
  }
  // The following code will crash with null pointer derefs when finding a
  // non-empty `TracedReferenceBase` when `CppHeap` is in detached mode.
  Address* traced_handle_location =
      BasicTracedReferenceExtractor::GetObjectSlotForMarking(ref);
  // We cannot assume that the reference is non-null as we may get here by
  // tracing an ephemeron which doesn't have early bailouts, see
  // `cppgc::Visitor::TraceEphemeron()` for non-Member values.
  if (!traced_handle_location) {
    return;
  }
  Tagged<Object> object = TracedHandles::GetObject(traced_handle_location);
  // Verification runs after unamrked nodes are freed. The node for this
  // TracedReference should still be marked as in use.
  TracedHandles::VerifyValidInUseNode(traced_handle_location);
  if (!IsHeapObject(object)) return;
  Tagged<HeapObject> heap_object = HeapObject::cast(object);
  // If the page as already been swept, the marked bits would have already been
  // cleared. Also the TracedReference may point to the middle of a free space.
  if (!IsObjectStart(MemoryChunk::FromHeapObject(heap_object), heap_object) ||
      IsFreeSpaceOrFiller(object)) {
    FATAL(
        "MarkingVerifier: Encountered unmarked TracedReference.\n"
        "#\n"
        "# Hint:\n"
        "#   %s (%p)\n"
        "#     \\-> TracedReference (%p)",
        parent_ ? parent_->GetName().value : "Stack",
        parent_ ? parent_->ObjectStart() : nullptr, &ref);
  }
  if (MemoryChunk::FromHeapObject(heap_object)->SweepingDone()) return;
  if (!ShouldHaveMarkedObject(heap_, heap_object)) return;
  if (!heap_->non_atomic_marking_state()->IsMarked(heap_object)) {
    FATAL(
        "MarkingVerifier: Encountered unmarked TracedReference.\n"
        "#\n"
        "# Hint:\n"
        "#   %s (%p)\n"
        "#     \\-> TracedReference (%p)",
        parent_ ? parent_->GetName().value : "Stack",
        parent_ ? parent_->ObjectStart() : nullptr, &ref);
  }
}

UnifiedHeapMarkingVerifier::UnifiedHeapMarkingVerifier(
    Isolate* isolate, cppgc::internal::HeapBase& heap_base,
    cppgc::internal::CollectionType collection_type)
    : MarkingVerifierBase(
          heap_base, collection_type, state_,
          std::make_unique<UnifiedHeapVerificationVisitor>(state_)),
      state_(isolate ? isolate->heap() : nullptr) {}

}  // namespace internal
}  // namespace v8
