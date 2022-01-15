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

// A class which can maintain marking state for objects and track which objects
// are retained by the primary object according to the marking visitor, without
// modifying any state in the actual JS heap such as the marking bits.
//
// This class starts with a chosen object marked as grey and everything else
// white. It tracks object color using a hash map, to avoid surprising behaviors
// such as IsBlackOrGrey() being false immediately after a call to
// WhiteToGrey().
class ReferenceSummarizerMarkingState final {
 public:
  explicit ReferenceSummarizerMarkingState(HeapObject object)
      : primary_object_(object) {
    // We're about to visit the primary object, so it should be grey.
    marking_states_[primary_object_] = kGrey;
  }

  // Retrieves the references that were collected by this marker. This operation
  // transfers ownership of the set, so calling it again would yield an empty
  // result.
  std::unordered_set<HeapObject, Object::Hasher>
  DestructivelyRetrieveReferences() {
    return std::move(references_);
  }

  // Standard marking visitor functions:

  bool IsWhite(HeapObject obj) const { return GetState(obj) == kWhite; }

  bool IsBlackOrGrey(HeapObject obj) const { return !IsWhite(obj); }

  bool WhiteToGrey(HeapObject obj) {
    if (IsWhite(obj)) {
      marking_states_[obj] = kGrey;
      return true;
    }
    return false;
  }

  bool GreyToBlack(HeapObject obj) {
    if (GetState(obj) == kGrey) {
      marking_states_[obj] = kBlack;
      return true;
    }
    return false;
  }

  // Declares that this marking state is collecting retainers, so the marking
  // visitor must fully visit each object and can't update on-heap state.
  static constexpr bool kCollectRetainers = true;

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
  enum State {
    kWhite,
    kGrey,
    kBlack,
  };

  State GetState(HeapObject object) const {
    auto it = marking_states_.find(object);
    return it == marking_states_.end() ? kWhite : it->second;
  }

  std::unordered_map<HeapObject, State, Object::Hasher> marking_states_;

  std::unordered_set<HeapObject, Object::Hasher> references_;

  HeapObject primary_object_;
};

void AddWeakReferenceToSummary(ReferenceSummary* summary, HeapObject target) {
  // Add to the weak references set only if the object is not in the strong
  // references set. This allows for a stricter result contract: nothing will
  // ever be included in both sets. Otherwise, an object which is both strongly
  // and weakly referenced would maybe be included in the weak references set,
  // depending on iteration order. Such a behavior would still be deterministic,
  // because iteration order is clearly defined, but would mean that the
  // consumer of the summary has to handle more possibilities.
  if (summary->strong_references.find(target) ==
      summary->strong_references.end()) {
    summary->weak_references.insert(target);
  }
}

}  // namespace

ReferenceSummarizer::ReferenceSummarizer(Heap* heap)
    : heap_(heap),
      weak_objects_for_summarizing_references_(
          std::make_unique<WeakObjects>()) {}
ReferenceSummarizer::~ReferenceSummarizer() = default;

ReferenceSummary ReferenceSummarizer::SummarizeReferencesFrom(
    HeapObject obj, ReferenceSummary::Type type) const {
  ReferenceSummary summary;
  ReferenceSummarizerMarkingState marking_state(obj);
  MarkingWorklists marking_worklists;
  MarkingWorklists::Local local_marking_worklists(&marking_worklists);
  WeakObjects::Local local_weak_objects(
      weak_objects_for_summarizing_references_.get());

  MainMarkingVisitor<ReferenceSummarizerMarkingState> visitor(
      &marking_state, &local_marking_worklists, &local_weak_objects, heap_,
      0 /*mark_compact_epoch*/, {} /*code_flush_mode*/,
      false /*embedder_tracing_enabled*/, true /*should_keep_ages_unchanged*/);
  visitor.Visit(obj.map(), obj);
  summary.strong_references = marking_state.DestructivelyRetrieveReferences();

  // Extract the weak references from the weak objects lists.
  local_weak_objects.Publish();
  if (type == ReferenceSummary::kAll) {
    weak_objects_for_summarizing_references_->ephemeron_hash_tables.Iterate(
        [&](EphemeronHashTable table) {
          if (table != obj) return;
          for (InternalIndex i : table.IterateEntries()) {
            int key_index = EphemeronHashTable::EntryToIndex(i) +
                            EphemeronHashTable::kEntryKeyIndex;
            int value_index = EphemeronHashTable::EntryToValueIndex(i);
            Object key = table.get(key_index);
            if (key.IsHeapObject()) {
              AddWeakReferenceToSummary(&summary, HeapObject::cast(key));
            }
            Object value = table.get(value_index);
            if (value.IsHeapObject()) {
              AddWeakReferenceToSummary(&summary, HeapObject::cast(value));
            }
          }
        });

    weak_objects_for_summarizing_references_->weak_references.Iterate(
        [&](HeapObjectAndSlot pair) {
          if (pair.first != obj) return;
          MaybeObjectSlot location(pair.second);
          HeapObject target = (*location)->GetHeapObjectAssumeWeak();
          AddWeakReferenceToSummary(&summary, target);
        });

    weak_objects_for_summarizing_references_->weak_objects_in_code.Iterate(
        [&](HeapObjectAndCode pair) {
          if (pair.second != obj) return;
          AddWeakReferenceToSummary(&summary, pair.first);
        });

    weak_objects_for_summarizing_references_->js_weak_refs.Iterate(
        [&](JSWeakRef js_weak_ref) {
          if (js_weak_ref != obj) return;
          AddWeakReferenceToSummary(&summary, js_weak_ref.target());
        });

    weak_objects_for_summarizing_references_->weak_cells.Iterate(
        [&](WeakCell weak_cell) {
          if (weak_cell != obj) return;
          AddWeakReferenceToSummary(&summary, weak_cell.target());
          AddWeakReferenceToSummary(&summary, weak_cell.unregister_token());
        });
  }

  // Clean up temporary state.
  weak_objects_for_summarizing_references_->Clear();
  local_marking_worklists.Publish();
  marking_worklists.Clear();

  return summary;
}

}  // namespace internal
}  // namespace v8
