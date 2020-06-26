// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marker.h"

#include <memory>

#include "include/cppgc/internal/process-heap.h"
#include "src/heap/base/stack.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-page-inl.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/marking-inl.h"
#include "src/heap/cppgc/marking-visitor.h"
#include "src/heap/cppgc/stats-collector.h"
#include "src/heap/cppgc/visitor.h"

#if defined(CPPGC_CAGED_HEAP)
#include "include/cppgc/internal/caged-heap-local-data.h"
#endif

namespace cppgc {
namespace internal {

namespace {

void EnterIncrementalMarkingIfNeeded(Marker::MarkingConfig config,
                                     HeapBase& heap) {
  if (config.marking_type == Marker::MarkingConfig::MarkingType::kIncremental ||
      config.marking_type ==
          Marker::MarkingConfig::MarkingType::kIncrementalAndConcurrent) {
    ProcessHeap::EnterIncrementalOrConcurrentMarking();
  }
#if defined(CPPGC_CAGED_HEAP)
  heap.caged_heap().local_data().is_marking_in_progress = true;
#endif
}

void ExitIncrementalMarkingIfNeeded(Marker::MarkingConfig config,
                                    HeapBase& heap) {
  if (config.marking_type == Marker::MarkingConfig::MarkingType::kIncremental ||
      config.marking_type ==
          Marker::MarkingConfig::MarkingType::kIncrementalAndConcurrent) {
    ProcessHeap::ExitIncrementalOrConcurrentMarking();
  }
#if defined(CPPGC_CAGED_HEAP)
  heap.caged_heap().local_data().is_marking_in_progress = false;
#endif
}

// Visit remembered set that was recorded in the generational barrier.
void VisitRememberedSlots(HeapBase& heap, Marking& marking) {
#if defined(CPPGC_YOUNG_GENERATION)
  for (void* slot : heap.remembered_slots()) {
    auto& slot_header = BasePage::FromInnerAddress(&heap, slot)
                            ->ObjectHeaderFromInnerAddress(slot);
    if (slot_header.IsYoung()) continue;
    // The design of young generation requires collections to be executed at the
    // top level (with the guarantee that no objects are currently being in
    // construction). This can be ensured by running young GCs from safe points
    // or by reintroducing nested allocation scopes that avoid finalization.
    DCHECK(!MarkingVisitor::IsInConstruction(slot_header));

    void* value = *reinterpret_cast<void**>(slot);
    marking.DynamicallyMarkAddress(static_cast<Address>(value));
  }
#endif
}

// Assumes that all spaces have their LABs reset.
void ResetRememberedSet(HeapBase& heap) {
#if defined(CPPGC_YOUNG_GENERATION)
  auto& local_data = heap.caged_heap().local_data();
  local_data.age_table.Reset(&heap.caged_heap().allocator());
  heap.remembered_slots().clear();
#endif
}

template <typename Worklist, typename Callback>
bool DrainWorklistWithDeadline(v8::base::TimeTicks deadline, Worklist* worklist,
                               Callback callback, int task_id) {
  const size_t kDeadlineCheckInterval = 1250;

  size_t processed_callback_count = 0;
  typename Worklist::View view(worklist, task_id);
  typename Worklist::EntryType item;
  while (view.Pop(&item)) {
    callback(item);
    if (++processed_callback_count == kDeadlineCheckInterval) {
      if (deadline <= v8::base::TimeTicks::Now()) {
        return false;
      }
      processed_callback_count = 0;
    }
  }
  return true;
}

}  // namespace

constexpr int Marker::kMutatorThreadId;

class GlobalMarkingImpl final : public GlobalMarking {
 public:
  explicit GlobalMarkingImpl(HeapBase& heap)
      : mutator_marking_(std::make_unique<Marking>(
            heap, &marking_worklist_, &not_fully_constructed_worklist_,
            &weak_callback_worklist_, Marker::kMutatorThreadId)),
        marking_visitor_(
            std::make_unique<MarkingVisitor>(heap, *mutator_marking_.get())),
        conservative_marking_visitor_(
            std::make_unique<ConservativeMarkingVisitor>(
                heap, *mutator_marking_.get(), *marking_visitor_.get())) {}

  cppgc::Visitor& visitor() const final { return *marking_visitor_.get(); }
  ConservativeTracingVisitor& conservative_visitor() const final {
    return *conservative_marking_visitor_.get();
  }
  Marking& marking() const final { return *mutator_marking_.get(); }
  heap::base::StackVisitor& stack_visitor() const final {
    return *conservative_marking_visitor_.get();
  }

 private:
  std::unique_ptr<Marking> mutator_marking_;
  std::unique_ptr<MarkingVisitor> marking_visitor_;
  std::unique_ptr<ConservativeMarkingVisitor> conservative_marking_visitor_;
};

Marker::Marker(HeapBase& heap)
    : heap_(heap),
      marking_data_(new GlobalMarkingImpl(heap))
// mutator_marking_(std::make_unique<Marking>(
//     heap, &marking_worklist_, &not_fully_constructed_worklist_,
//     &weak_callback_worklist_, Marker::kMutatorThreadId)),
// marking_visitor_(std::make_unique<MutatorThreadMarkingVisitor>(this)),
// conservative_marking_visitor_(
//     std::make_unique<ConservativeMarkingVisitor>(
//         heap, *mutator_marking_.get(), *marking_visitor_.get()))
{}

Marker::~Marker() {
  // The fixed point iteration may have found not-fully-constructed objects.
  // Such objects should have already been found through the stack scan though
  // and should thus already be marked.
  if (!marking_data_->not_fully_constructed_worklist()->IsEmpty()) {
#if DEBUG
    DCHECK_NE(MarkingConfig::StackState::kNoHeapPointers, config_.stack_state);
    GlobalMarking::NotFullyConstructedItem item;
    GlobalMarking::NotFullyConstructedWorklist::View view(
        marking_data_->not_fully_constructed_worklist(), kMutatorThreadId);
    while (view.Pop(&item)) {
      const HeapObjectHeader& header =
          BasePage::FromPayload(item)->ObjectHeaderFromInnerAddress(
              static_cast<ConstAddress>(item));
      DCHECK(header.IsMarked());
    }
#else
    not_fully_constructed_worklist_.Clear();
#endif
  }
}

void Marker::StartMarking(MarkingConfig config) {
  heap().stats_collector()->NotifyMarkingStarted();

  config_ = config;
  VisitRoots();
  EnterIncrementalMarkingIfNeeded(config, heap());
}

void Marker::EnterAtomicPause(MarkingConfig config) {
  ExitIncrementalMarkingIfNeeded(config_, heap());
  config_ = config;

  // VisitRoots also resets the LABs.
  VisitRoots();
  if (config_.stack_state == MarkingConfig::StackState::kNoHeapPointers) {
    FlushNotFullyConstructedObjects();
  } else {
    MarkNotFullyConstructedObjects();
  }
}

void Marker::LeaveAtomicPause() {
  ResetRememberedSet(heap());
  heap().stats_collector()->NotifyMarkingCompleted(marking().marked_bytes());
}

void Marker::FinishMarking(MarkingConfig config) {
  EnterAtomicPause(config);
  AdvanceMarkingWithDeadline(v8::base::TimeDelta::Max());
  LeaveAtomicPause();
}

void Marker::ProcessWeakness() {
  heap().GetWeakPersistentRegion().Trace(&visitor());

  // Call weak callbacks on objects that may now be pointing to dead objects.
  GlobalMarking::WeakCallbackItem item;
  LivenessBroker broker = LivenessBrokerFactory::Create();
  GlobalMarking::WeakCallbackWorklist::View view(
      marking_data_->weak_callback_worklist(), kMutatorThreadId);
  while (view.Pop(&item)) {
    item.callback(broker, item.parameter);
  }
  // Weak callbacks should not add any new objects for marking.
  DCHECK(marking_data_->marking_worklist()->IsEmpty());
}

void Marker::VisitRoots() {
  // Reset LABs before scanning roots. LABs are cleared to allow
  // ObjectStartBitmap handling without considering LABs.
  heap().object_allocator().ResetLinearAllocationBuffers();

  heap().GetStrongPersistentRegion().Trace(&visitor());
  if (config_.stack_state != MarkingConfig::StackState::kNoHeapPointers) {
    heap().stack()->IteratePointers(&stack_visitor());
  }
  if (config_.collection_type == MarkingConfig::CollectionType::kMinor) {
    VisitRememberedSlots(heap(), marking());
  }
}

bool Marker::AdvanceMarkingWithDeadline(v8::base::TimeDelta duration) {
  v8::base::TimeTicks deadline = v8::base::TimeTicks::Now() + duration;

  do {
    // Convert |previously_not_fully_constructed_worklist_| to
    // |marking_worklist_|. This merely re-adds items with the proper
    // callbacks.
    if (!DrainWorklistWithDeadline(
            deadline,
            marking_data_->previously_not_fully_constructed_worklist(),
            [this](GlobalMarking::NotFullyConstructedItem& item) {
              marking().DynamicallyMarkAddress(
                  reinterpret_cast<ConstAddress>(item));
            },
            kMutatorThreadId))
      return false;

    if (!DrainWorklistWithDeadline(
            deadline, marking_data_->marking_worklist(),
            [this](const GlobalMarking::MarkingItem& item) {
              const HeapObjectHeader& header =
                  HeapObjectHeader::FromPayload(item.base_object_payload);
              DCHECK(!header.IsInConstruction<
                      HeapObjectHeader::AccessMode::kNonAtomic>());
              item.callback(&visitor(), item.base_object_payload);
              marking().AccountMarkedBytes(header);
            },
            kMutatorThreadId))
      return false;

    if (!DrainWorklistWithDeadline(
            deadline, marking_data_->write_barrier_worklist(),
            [this](HeapObjectHeader* header) {
              DCHECK(header);
              DCHECK(!header->IsInConstruction<
                      HeapObjectHeader::AccessMode::kNonAtomic>());
              const GCInfo& gcinfo =
                  GlobalGCInfoTable::GCInfoFromIndex(header->GetGCInfoIndex());
              gcinfo.trace(&visitor(), header->Payload());
              marking().AccountMarkedBytes(*header);
            },
            kMutatorThreadId))
      return false;
  } while (
      !marking_data_->marking_worklist()->IsLocalViewEmpty(kMutatorThreadId));

  return true;
}

void Marker::FlushNotFullyConstructedObjects() {
  auto* not_fully_constructed_worklist =
      marking_data_->not_fully_constructed_worklist();
  if (!not_fully_constructed_worklist->IsLocalViewEmpty(kMutatorThreadId)) {
    not_fully_constructed_worklist->FlushToGlobal(kMutatorThreadId);
    marking_data_->previously_not_fully_constructed_worklist()->MergeGlobalPool(
        not_fully_constructed_worklist);
  }
  DCHECK(not_fully_constructed_worklist->IsLocalViewEmpty(kMutatorThreadId));
}

void Marker::MarkNotFullyConstructedObjects() {
  GlobalMarking::NotFullyConstructedItem item;
  GlobalMarking::NotFullyConstructedWorklist::View view(
      marking_data_->not_fully_constructed_worklist(), kMutatorThreadId);
  while (view.Pop(&item)) {
    conservative_visitor().TraceConservativelyIfNeeded(item);
  }
}

void Marker::ClearAllWorklistsForTesting() {
  marking_data_->marking_worklist()->Clear();
  marking_data_->not_fully_constructed_worklist()->Clear();
  marking_data_->previously_not_fully_constructed_worklist()->Clear();
  marking_data_->write_barrier_worklist()->Clear();
  marking_data_->weak_callback_worklist()->Clear();
}

}  // namespace internal
}  // namespace cppgc
