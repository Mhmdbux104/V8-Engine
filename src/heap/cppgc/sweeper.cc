// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/sweeper.h"

#include <thread>  // NOLINT
#include <vector>

#include "src/base/platform/mutex.h"
#include "src/heap/cppgc/free-list.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap-space.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/object-start-bitmap-inl.h"
#include "src/heap/cppgc/object-start-bitmap.h"
#include "src/heap/cppgc/raw-heap.h"
#include "src/heap/cppgc/sanitizers.h"

namespace cppgc {
namespace internal {

namespace {

class ObjectStartBitmapVerifier
    : private HeapVisitor<ObjectStartBitmapVerifier> {
  friend class HeapVisitor<ObjectStartBitmapVerifier>;

 public:
  void Verify(RawHeap* heap) { Traverse(heap); }

 private:
  bool VisitNormalPage(NormalPage* page) {
    // Remember bitmap and reset previous pointer.
    bitmap_ = &page->object_start_bitmap();
    prev_ = nullptr;
    return false;
  }

  bool VisitHeapObjectHeader(HeapObjectHeader* header) {
    if (header->IsLargeObject()) return true;

    auto* raw_header = reinterpret_cast<ConstAddress>(header);
    CHECK(bitmap_->CheckBit(raw_header));
    if (prev_) {
      CHECK_EQ(prev_, bitmap_->FindHeader(raw_header - 1));
    }
    prev_ = header;
    return true;
  }

  ObjectStartBitmap* bitmap_ = nullptr;
  HeapObjectHeader* prev_ = nullptr;
};

template <typename T>
class ThreadSafeStack {
 public:
  ThreadSafeStack() = default;

  void Push(T t) {
    v8::base::LockGuard<v8::base::Mutex> lock(&mutex_);
    vector_.push_back(std::move(t));
  }

  T Pop() {
    v8::base::LockGuard<v8::base::Mutex> lock(&mutex_);
    if (vector_.empty()) return {};
    T top = std::move(vector_.back());
    vector_.pop_back();
    return top;
  }

  template <typename It>
  void Insert(It begin, It end) {
    v8::base::LockGuard<v8::base::Mutex> lock(&mutex_);
    vector_.insert(vector_.end(), begin, end);
  }

  bool IsEmpty() const {
    v8::base::LockGuard<v8::base::Mutex> lock(&mutex_);
    return vector_.empty();
  }

 private:
  std::vector<T> vector_;
  mutable v8::base::Mutex mutex_;
};

struct SpaceState {
  struct SweptPageState {
    BasePage* page = nullptr;
    std::vector<HeapObjectHeader*> unfinalized_objects;
    FreeList cached_free_list;
    std::vector<FreeList::Block> unfinalized_free_list;
    bool is_empty = false;
  };

  ThreadSafeStack<BasePage*> unswept_pages;
  ThreadSafeStack<SweptPageState> swept_unfinalized_pages;
};
using SpaceStates = std::vector<SpaceState>;

class InlinedFinalizationPolicy {
 public:
  using ResultType = bool;

  explicit InlinedFinalizationPolicy(BasePage* page) : page_(page) {}

  void FinalizeObject(HeapObjectHeader* header, size_t size) {
    header->Finalize();
    SET_MEMORY_INACCESIBLE(header, size);
  }

  void AddToFreeList(Address start, size_t size) {
    auto* space = NormalPageSpace::From(page_->space());
    space->AddToFreeList(start, size);
  }

  ResultType GetResult(bool is_empty) { return is_empty; }

 private:
  BasePage* page_;
};

// This acts as a builder that produces page state for mutator processing.
class DeferredFinalizationPolicy {
 public:
  using ResultType = SpaceState::SweptPageState;

  explicit DeferredFinalizationPolicy(BasePage* page) { result_.page = page; }

  void FinalizeObject(HeapObjectHeader* header, size_t size) {
    if (header->IsFinalizable()) {
      result_.unfinalized_objects.push_back({header});
      found_finalizer_ = true;
    } else {
      SET_MEMORY_INACCESIBLE(header, size);
    }
  }

  void AddToFreeList(Address start, size_t size) {
    NormalPage::From(result_.page)->object_start_bitmap().SetBit(start);
    if (found_finalizer_) {
      result_.unfinalized_free_list.push_back({start, size});
    } else {
      result_.cached_free_list.Add({start, size});
    }
    found_finalizer_ = false;
  }

  ResultType&& GetResult(bool is_empty) {
    result_.is_empty = is_empty;
    return std::move(result_);
  }

 private:
  ResultType result_;
  bool found_finalizer_ = false;
};

template <typename FinalizationPolicy>
typename FinalizationPolicy::ResultType SweepNormalPage(NormalPage* page) {
  constexpr auto kAtomicAccess = HeapObjectHeader::AccessMode::kAtomic;
  FinalizationPolicy result(page);

  ObjectStartBitmap& bitmap = page->object_start_bitmap();
  bitmap.Clear();

  Address start_of_gap = page->PayloadStart();
  for (Address begin = page->PayloadStart(), end = page->PayloadEnd();
       begin != end;) {
    HeapObjectHeader* header = reinterpret_cast<HeapObjectHeader*>(begin);
    const size_t size = header->GetSize();
    // Check if this is a free list entry.
    if (header->IsFree<kAtomicAccess>()) {
      SET_MEMORY_INACCESIBLE(header, std::min(kFreeListEntrySize, size));
      begin += size;
      continue;
    }
    // Check if object is not marked (not reachable).
    if (!header->IsMarked<kAtomicAccess>()) {
      result.FinalizeObject(header, size);
      begin += size;
      continue;
    }
    // The object is alive.
    const Address header_address = reinterpret_cast<Address>(header);
    if (start_of_gap != header_address) {
      result.AddToFreeList(start_of_gap,
                           static_cast<size_t>(header_address - start_of_gap));
    }
    header->Unmark<kAtomicAccess>();
    bitmap.SetBit(begin);
    begin += size;
    start_of_gap = begin;
  }

  if (start_of_gap != page->PayloadStart() &&
      start_of_gap != page->PayloadEnd()) {
    result.AddToFreeList(
        start_of_gap, static_cast<size_t>(page->PayloadEnd() - start_of_gap));
  }

  const bool is_empty = (start_of_gap == page->PayloadStart());
  return result.GetResult(is_empty);
}

// This visitor:
// - resets linear allocation buffers and clears free lists for all spaces;
// - moves all Heap pages to local Sweeper's state (SpaceStates).
class PrepareForSweepVisitor final
    : public HeapVisitor<PrepareForSweepVisitor> {
 public:
  explicit PrepareForSweepVisitor(SpaceStates* states) : states_(states) {}

  bool VisitNormalPageSpace(NormalPageSpace* space) {
    space->ResetLinearAllocationBuffer();
    space->free_list().Clear();
    ExtractPages(space);
    return true;
  }

  bool VisitLargePageSpace(LargePageSpace* space) {
    ExtractPages(space);
    return true;
  }

 private:
  void ExtractPages(BaseSpace* space) {
    BaseSpace::Pages space_pages = space->RemoveAllPages();
    (*states_)[space->index()].unswept_pages.Insert(space_pages.begin(),
                                                    space_pages.end());
  }

  SpaceStates* states_;
};

class MutatorThreadSweepVisitor final
    : private HeapVisitor<MutatorThreadSweepVisitor> {
  friend class HeapVisitor<MutatorThreadSweepVisitor>;

 public:
  explicit MutatorThreadSweepVisitor(SpaceStates* space_states) {
    for (SpaceState& state : *space_states) {
      while (BasePage* page = state.unswept_pages.Pop()) {
        Traverse(page);
      }
    }
  }

 private:
  bool VisitNormalPage(NormalPage* page) {
    const bool is_empty = SweepNormalPage<InlinedFinalizationPolicy>(page);
    if (is_empty) {
      NormalPage::Destroy(page);
    } else {
      page->space()->AddPage(page);
    }
    return true;
  }

  bool VisitLargePage(LargePage* page) {
    if (page->ObjectHeader()->IsMarked()) {
      page->space()->AddPage(page);
    } else {
      page->ObjectHeader()->Finalize();
      LargePage::Destroy(page);
    }
    return true;
  }
};

class ConcurrentSweepVisitor : private HeapVisitor<ConcurrentSweepVisitor> {
  friend class HeapVisitor<ConcurrentSweepVisitor>;

 public:
  explicit ConcurrentSweepVisitor(SpaceStates* states) : states_(states) {
    for (SpaceState& state : *states_) {
      while (BasePage* page = state.unswept_pages.Pop()) {
        Traverse(page);
      }
    }
  }

 private:
  bool VisitNormalPage(NormalPage* page) {
    SpaceState::SweptPageState sweep_result =
        SweepNormalPage<DeferredFinalizationPolicy>(page);
    const size_t space_index = page->space()->index();
    DCHECK_GT(states_->size(), space_index);
    SpaceState& space_state = (*states_)[space_index];
    space_state.swept_unfinalized_pages.Push(std::move(sweep_result));
    return true;
  }

  bool VisitLargePage(LargePage* page) {
    if (page->ObjectHeader()->IsMarked()) {
      page->space()->AddPage(page);
      return true;
    }
    const size_t space_index = page->space()->index();
    DCHECK_GT(states_->size(), space_index);
    SpaceState& state = (*states_)[space_index];
    state.swept_unfinalized_pages.Push(
        {page, {page->ObjectHeader()}, {}, {}, true});
    return true;
  }

  SpaceStates* states_;
};

void FinalizeSweep(SpaceStates* states) {
  for (SpaceState& state : *states) {
    do {
      auto page_state = state.swept_unfinalized_pages.Pop();
      BasePage* page = page_state.page;
      if (!page) break;

      // Call finalizers.
      for (HeapObjectHeader* object : page_state.unfinalized_objects) {
        object->Finalize();
      }

      // Unmap page if empty.
      if (page_state.is_empty) {
        BasePage::Destroy(page);
        continue;
      }

      DCHECK(!page->is_large());

      // Merge freelists without finalizers.
      FreeList& space_freelist =
          NormalPageSpace::From(page->space())->free_list();
      space_freelist.Append(std::move(page_state.cached_free_list));

      // Merge freelist with finalizers.
      for (auto entry : page_state.unfinalized_free_list) {
        space_freelist.Add(std::move(entry));
      }

      // Add the page to the space.
      page->space()->AddPage(page);
    } while (true);
  }
}

}  // namespace

class Sweeper::SweeperImpl final {
 public:
  explicit SweeperImpl(RawHeap* heap)
      : heap_(heap), space_states_(heap->size()) {}

  void Start(Config config) {
    is_in_progress_ = true;
#if DEBUG
    ObjectStartBitmapVerifier().Verify(heap_);
#endif
    PrepareForSweepVisitor(&space_states_).Traverse(heap_);
    if (config == Config::kAtomic) {
      Finish();
    } else {
      DCHECK_EQ(Config::kIncrementalAndConcurrent, config);
      // TODO(chromium:1056170): Schedule concurrent sweeping.
      sweeper_thread_ =
          std::thread{[this] { ConcurrentSweepVisitor v(&space_states_); }};
    }
  }

  void Finish() {
    if (!is_in_progress_) return;

    FinalizeSweep(&space_states_);

    MutatorThreadSweepVisitor s(&space_states_);

    if (sweeper_thread_.joinable()) {
      sweeper_thread_.join();
    }

    FinalizeSweep(&space_states_);

    is_in_progress_ = false;
  }

 private:
  RawHeap* heap_;
  SpaceStates space_states_;
  std::thread sweeper_thread_;
  bool is_in_progress_ = false;
};

Sweeper::Sweeper(RawHeap* heap) : impl_(std::make_unique<SweeperImpl>(heap)) {}
Sweeper::~Sweeper() = default;

void Sweeper::Start(Config config) { impl_->Start(config); }
void Sweeper::Finish() { impl_->Finish(); }

}  // namespace internal
}  // namespace cppgc
