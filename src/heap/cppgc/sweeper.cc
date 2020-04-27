// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/sweeper.h"

#include <string.h>

#include "src/heap/cppgc/free-list.h"
#include "src/heap/cppgc/heap-arena.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/raw-heap.h"

#define SET_MEMORY_INACCESIBLE(address, size) memset((address), 0, (size))

namespace cppgc {
namespace internal {

namespace {

enum class FinalizationType { kInlined, kDeferred };

struct FutureFreelistEntry {
  Address start;
  size_t size;
};

struct ConcurrentPageSweepResult {
  FreeList cached_freelist;
  std::vector<FutureFreelistEntry> unfinalized_freelist;
  std::vector<HeapObjectHeader*> unfinalized_objects;
  bool is_empty = false;
};

class InlinedFinalizationPolicy {
 public:
  using ResultType = bool;

  void FinalizeObject(HeapObjectHeader* header) {
    header->Finalize();
    SET_MEMORY_INACCESIBLE(header, header->GetSize());
  }

  void AddToFreeList(Address start, size_t size, NormalPage* page, bool) {
    auto* arena = static_cast<NormalPageArena*>(page->GetArena());
    arena->GetFreeList().Add({start, size});
  }

  ResultType GetResult(bool is_empty) { return is_empty; }
};

// Acts as a builder producing the result for mutator processing.
class DeferredFinalizationPolicy {
 public:
  using ResultType = ConcurrentPageSweepResult;

  void FinalizeObject(HeapObjectHeader* header) {
    if (header->IsFinalizable()) {
      result_.unfinalized_objects.push_back({header});
    } else {
      SET_MEMORY_INACCESIBLE(header, header->GetSize());
    }
  }

  void AddToFreeList(Address start, size_t size, NormalPage* page,
                     bool found_finalizer) {
    if (found_finalizer) {
      result_.unfinalized_freelist.push_back({start, size});
    } else {
      result_.cached_freelist.Add({start, size});
    }
  }

  ResultType&& GetResult(bool is_empty) {
    result_.is_empty = is_empty;
    return std::move(result_);
  }

 private:
  ResultType result_;
};

template <typename FinalizationPolicy>
typename FinalizationPolicy::ResultType SweepNormalPage(NormalPage* page) {
  FinalizationPolicy result;
  constexpr auto kAtomicAccess = HeapObjectHeader::AccessMode::kAtomic;
  bool found_finalizer = false;

  Address start_of_gap = page->PayloadStart();
  for (Address begin = page->PayloadStart(), end = page->PayloadEnd();
       begin != end;) {
    HeapObjectHeader* header = reinterpret_cast<HeapObjectHeader*>(begin);
    const size_t size = header->GetSize();
    // Check if this is a free list entry.
    if (header->IsFree<kAtomicAccess>()) {
      SET_MEMORY_INACCESIBLE(header, kFreeListEntrySize);
      begin += size;
      continue;
    }
    // Check if object is not marked (not reachable).
    if (!header->IsMarked<kAtomicAccess>()) {
      result.FinalizeObject(header);
      begin += size;
      continue;
    }
    // The object is alive.
    const Address header_address = reinterpret_cast<Address>(header);
    if (start_of_gap != header_address) {
      result.AddToFreeList(start_of_gap, header_address - start_of_gap, page,
                           found_finalizer);
      found_finalizer = false;
    }
    header->Unmark<kAtomicAccess>();
    begin += size;
    start_of_gap = begin;
  }

  if (start_of_gap != page->PayloadStart() &&
      start_of_gap != page->PayloadEnd()) {
    result.AddToFreeList(start_of_gap, page->PayloadEnd() - start_of_gap, page,
                         found_finalizer);
  }

  const bool is_empty = (start_of_gap == page->PayloadStart());
  return result.GetResult(is_empty);
}

}  // namespace

class Sweeper::PrepareForSweepVisitor
    : public HeapVisitor<Sweeper::PrepareForSweepVisitor> {
  friend class HeapVisitor<Sweeper::PrepareForSweepVisitor>;

 public:
  explicit PrepareForSweepVisitor(const RawHeap& heap, ArenaStates* states)
      : states_(states) {
    states_->resize(heap.size());
  }

 private:
  bool VisitNormalPageArena(NormalPageArena* arena) {
    ResetFreeList(arena);
    (*states_)[arena->Index()].unswept_pages = arena->ExtractPages();
    return true;
  }

  bool VisitLargePageArena(LargePageArena* arena) {
    (*states_)[arena->Index()].unswept_pages = arena->ExtractPages();
    return true;
  }

  void ResetFreeList(NormalPageArena* arena) {
    arena->ResetLinearAllocation();
    arena->GetFreeList().Clear();
  }

  ArenaStates* states_;
};

class Sweeper::MutatorSweepVisitor
    : public HeapVisitor<Sweeper::MutatorSweepVisitor> {
  friend class HeapVisitor<Sweeper::MutatorSweepVisitor>;

 private:
  bool VisitNormalPage(NormalPage* page) {
    const bool is_empty = SweepNormalPage<InlinedFinalizationPolicy>(page);
    if (is_empty) {
      NormalPage::Destroy(page);
    } else {
      page->GetArena()->AddPage(page);
    }
    return true;
  }

  bool VisitLargePage(LargePage* page) {
    if (page->ObjectHeader()->IsMarked()) return true;
    LargePage::Destroy(page);
    return true;
  }
};

class Sweeper::ConcurrentSweepVisitor
    : public HeapVisitor<Sweeper::ConcurrentSweepVisitor> {
  friend class HeapVisitor<Sweeper::ConcurrentSweepVisitor>;

 public:
  explicit ConcurrentSweepVisitor(ArenaStates* states) : states_(states) {}

 private:
  bool VisitNormalPage(NormalPage* page) {
    ConcurrentPageSweepResult result =
        SweepNormalPage<DeferredFinalizationPolicy>(page);
    const size_t arena_index = page->GetArena()->Index();
    DCHECK_GT(states_->size(), arena_index);
    ArenaState& state = (*states_)[arena_index];
    if (result.is_empty) {
      if (result.unfinalized_objects.size()) {
        state.swept_unfinalized_empty_pages.push_back(page);
      } else {
        NormalPage::Destroy(page);
      }
    } else {
      if (result.unfinalized_objects.size()) {
        state.swept_unfinalized_pages.push_back(page);
      } else {
        page->GetArena()->AddPage(page);
      }
    }
    return true;
  }

  ArenaStates* states_;
};

Sweeper::Sweeper() = default;

void Sweeper::Prepare(RawHeap* heap) {
  is_in_progress = true;
  arena_states_.clear();
  PrepareForSweepVisitor(*heap, &arena_states_).Traverse(heap);
}

void Sweeper::Complete(RawHeap* heap) {
  if (!is_in_progress) return;

  for (auto& arena : *heap) {
    Complete(arena.get());
  }
  is_in_progress = false;
}

void Sweeper::Complete(BaseArena* arena) {
  if (!is_in_progress) return;

  const size_t arena_index = arena->Index();
  DCHECK_GT(arena_states_.size(), arena_index);
  ArenaState& arena_state = arena_states_[arena_index];

  MutatorSweepVisitor page_sweeper;
  for (auto page : arena_state.unswept_pages) {
    page_sweeper.Traverse(page);
  }
}

}  // namespace internal
}  // namespace cppgc
