// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/reference-summarizer.h"

#include "src/heap/mark-compact-inl.h"
#include "src/heap/marking-visitor-inl.h"
#include "src/objects/embedder-data-array-inl.h"
#include "src/objects/js-array-buffer-inl.h"

namespace v8 {
namespace internal {

namespace {

// A class which acts as a MarkingState but does not actually update any marking
// bits. It reports all objects as white and all transitions as successful. It
// also tracks which objects are retained by the primary object according to the
// marking visitor.
class ReferenceSummarizerMarkingState final {
 public:
  // Declares that this marking state is collecting retainers, so the marking
  // visitor must fully visit each object and can't update on-heap state.
  static constexpr bool kCollectRetainers = true;

  explicit ReferenceSummarizerMarkingState(HeapObject object)
      : primary_object_(object) {}

  // Retrieves the references that were collected by this marker. This operation
  // transfers ownership of the set, so calling it again would yield an empty
  // result.
  ReferenceSummary DestructivelyRetrieveReferences() {
    auto tmp = std::move(references_);
    references_.strong_references.clear();
    references_.weak_references.clear();
    return tmp;
  }

  // Standard marking visitor functions:

  bool IsWhite(HeapObject obj) const { return true; }

  bool IsBlackOrGrey(HeapObject obj) const { return false; }

  bool WhiteToGrey(HeapObject obj) { return true; }

  bool GreyToBlack(HeapObject obj) { return true; }

  // Adds a retaining relationship found by the marking visitor.
  void AddStrongReferenceForReferenceSummarizer(HeapObject host,
                                                HeapObject obj) {
    // It's possible that the marking visitor handles multiple objects at once,
    // such as a Map and its DescriptorArray, but we're only interested in
    // references from the primary object.
    if (host == primary_object_) {
      references_.strong_references.insert(obj);
    }
  }

  // Adds a non-retaining weak reference found by the marking visitor. The value
  // in an ephemeron hash table entry is also included here, since it is not
  // known to be strong without further information about the key.
  void AddWeakReferenceForReferenceSummarizer(HeapObject host, HeapObject obj) {
    // It's possible that the marking visitor handles multiple objects at once,
    // such as a Map and its DescriptorArray, but we're only interested in
    // references from the primary object.
    if (host == primary_object_) {
      references_.weak_references.insert(obj);
    }
  }

 private:
  ReferenceSummary references_;

  HeapObject primary_object_;
};

}  // namespace

ReferenceSummary SummarizeReferencesFrom(Heap* heap, HeapObject obj,
                                         ReferenceSummary::Type type) {
  ReferenceSummarizerMarkingState marking_state(obj);
  MarkingWorklists marking_worklists;
  MarkingWorklists::Local local_marking_worklists(&marking_worklists);
  WeakObjects weak_objects;
  WeakObjects::Local local_weak_objects(&weak_objects);

  MainMarkingVisitor<ReferenceSummarizerMarkingState> visitor(
      &marking_state, &local_marking_worklists, &local_weak_objects, heap,
      0 /*mark_compact_epoch*/, {} /*code_flush_mode*/,
      false /*embedder_tracing_enabled*/, true /*should_keep_ages_unchanged*/);
  visitor.Visit(obj.map(), obj);

  // Clean up temporary state.
  local_weak_objects.Publish();
  weak_objects.Clear();
  local_marking_worklists.Publish();
  marking_worklists.Clear();

  return marking_state.DestructivelyRetrieveReferences();
}

}  // namespace internal
}  // namespace v8
