// Copyright 2021 the V8 project authors. All rights reserved.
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
  std::unordered_set<HeapObject, Object::Hasher>
  DestructivelyRetrieveReferences() {
    return std::move(references_);
  }

  // Standard marking visitor functions:

  bool IsWhite(HeapObject obj) const { return true; }

  bool IsBlackOrGrey(HeapObject obj) const { return false; }

  bool WhiteToGrey(HeapObject obj) { return true; }

  bool GreyToBlack(HeapObject obj) { return true; }

  // Adds a retaining relationship found by the marking visitor.
  void AddRetainerForReferenceSummarizer(HeapObject host, HeapObject obj) {
    // It's possible that the marking visitor handles multiple objects at once,
    // such as a Map and its DescriptorArray, but we're only interested in
    // references from the primary object.
    if (host == primary_object_) {
      references_.insert(obj);
    }
  }

 private:
  std::unordered_set<HeapObject, Object::Hasher> references_;

  HeapObject primary_object_;
};

}  // namespace

ReferenceSummary SummarizeReferencesFrom(Heap* heap, HeapObject obj,
                                         ReferenceSummary::Type type) {
  ReferenceSummary summary;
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
  summary.strong_references = marking_state.DestructivelyRetrieveReferences();

  // Extract the weak references from the weak objects lists.
  local_weak_objects.Publish();
  if (type == ReferenceSummary::kAll) {
    weak_objects.ephemeron_hash_tables.Iterate([&](EphemeronHashTable table) {
      if (table != obj) return;
      for (InternalIndex i : table.IterateEntries()) {
        int key_index = EphemeronHashTable::EntryToIndex(i) +
                        EphemeronHashTable::kEntryKeyIndex;
        int value_index = EphemeronHashTable::EntryToValueIndex(i);
        Object key = table.get(key_index);
        if (key.IsHeapObject()) {
          summary.weak_references.insert(HeapObject::cast(key));
        }
        Object value = table.get(value_index);
        if (value.IsHeapObject()) {
          summary.weak_references.insert(HeapObject::cast(value));
        }
      }
    });

    weak_objects.weak_references.Iterate([&](HeapObjectAndSlot pair) {
      if (pair.first != obj) return;
      MaybeObjectSlot location(pair.second);
      HeapObject target = (*location)->GetHeapObjectAssumeWeak();
      summary.weak_references.insert(target);
    });

    weak_objects.weak_objects_in_code.Iterate([&](HeapObjectAndCode pair) {
      if (pair.second != obj) return;
      summary.weak_references.insert(pair.first);
    });

    weak_objects.js_weak_refs.Iterate([&](JSWeakRef js_weak_ref) {
      if (js_weak_ref != obj) return;
      summary.weak_references.insert(js_weak_ref.target());
    });

    weak_objects.weak_cells.Iterate([&](WeakCell weak_cell) {
      if (weak_cell != obj) return;
      summary.weak_references.insert(weak_cell.target());
      summary.weak_references.insert(weak_cell.unregister_token());
    });
  }

  // Clean up temporary state.
  weak_objects.Clear();
  local_marking_worklists.Publish();
  marking_worklists.Clear();

  return summary;
}

}  // namespace internal
}  // namespace v8
