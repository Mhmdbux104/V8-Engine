// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/sweeper.h"

#include <string.h>
#include <array>

#include "src/heap/cppgc/free-list.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap-space.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/raw-heap.h"

#define SET_MEMORY_INACCESIBLE(address, size) memset((address), 0, (size))

namespace cppgc {
namespace internal {

namespace {

struct SpaceState {
  BaseSpace::Pages unswept_pages;
};
using SpaceStates = std::array<SpaceState, 9>;

bool SweepNormalPage(NormalPage* page) {
  constexpr auto kAtomicAccess = HeapObjectHeader::AccessMode::kAtomic;

  auto* space = NormalPageSpace::From(page->space());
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
      header->Finalize();
      SET_MEMORY_INACCESIBLE(header, header->GetSize());
      begin += size;
      continue;
    }
    // The object is alive.
    const Address header_address = reinterpret_cast<Address>(header);
    if (start_of_gap != header_address) {
      space->free_list().Add(
          {start_of_gap, static_cast<size_t>(header_address - start_of_gap)});
    }
    header->Unmark<kAtomicAccess>();
    begin += size;
    start_of_gap = begin;
  }

  if (start_of_gap != page->PayloadStart() &&
      start_of_gap != page->PayloadEnd()) {
    space->free_list().Add(
        {start_of_gap, static_cast<size_t>(page->PayloadEnd() - start_of_gap)});
  }

  const bool is_empty = (start_of_gap == page->PayloadStart());
  return is_empty;
}

class PrepareForSweepVisitor : public HeapVisitor<PrepareForSweepVisitor> {
 public:
  explicit PrepareForSweepVisitor(SpaceStates* states) : states_(states) {}

  bool VisitNormalPageSpace(NormalPageSpace* space) {
    space->ResetLinearAllocationBuffer();
    space->free_list().Clear();
    return false;
  }

  bool VisitNormalPage(NormalPage* page) {
    StealPage(page);
    return true;
  }

  bool VisitLargePage(LargePage* page) {
    StealPage(page);
    return true;
  }

 private:
  void StealPage(BasePage* page) {
    BaseSpace* space = page->space();
    space->RemovePage(page);
    (*states_)[space->index()].unswept_pages.push_back(page);
  }

  SpaceStates* states_;
};

class MutatorSweepVisitor : private HeapVisitor<MutatorSweepVisitor> {
  friend class HeapVisitor<MutatorSweepVisitor>;

 public:
  explicit MutatorSweepVisitor(SpaceStates* space_states) {
    for (SpaceState& state : *space_states) {
      for (BasePage* page : state.unswept_pages) {
        Traverse(page);
      }
      state.unswept_pages.clear();
    }
  }

 private:
  bool VisitNormalPage(NormalPage* page) {
    const bool is_empty = SweepNormalPage(page);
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
      return true;
    }
    page->ObjectHeader()->Finalize();
    LargePage::Destroy(page);
    return true;
  }
};

}  // namespace

class Sweeper::SweeperImpl {
 public:
  explicit SweeperImpl(RawHeap* heap) : heap_(heap) {}

  void Prepare() { PrepareForSweepVisitor(&space_states_).Traverse(heap_); }

  void Start(Config config) {
    is_in_progress_ = true;
    if (config == Config::kAtomic) {
      Finish();
    } else {
      DCHECK_EQ(Config::kConcurrent, config);
      // TODO(chromium:1056170): Schedule concurrent sweeping.
    }
  }

  void Finish() {
    if (!is_in_progress_) return;

    MutatorSweepVisitor s(&space_states_);

    is_in_progress_ = false;
  }

 private:
  SpaceStates space_states_;
  RawHeap* heap_;
  bool is_in_progress_;
};

Sweeper::Sweeper(RawHeap* heap) : impl_(std::make_unique<SweeperImpl>(heap)) {}
Sweeper::~Sweeper() = default;

void Sweeper::Prepare() { impl_->Prepare(); }
void Sweeper::Start(Config config) { impl_->Start(config); }
void Sweeper::Finish() { impl_->Finish(); }

}  // namespace internal
}  // namespace cppgc
