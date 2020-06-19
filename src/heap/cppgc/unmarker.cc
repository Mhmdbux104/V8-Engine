// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/unmarker.h"

#include <algorithm>
#include <atomic>
#include <vector>

#include "src/heap/cppgc/free-list-inl.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {

namespace {

class AtomicUnmarkVisitor final : public HeapVisitor<AtomicUnmarkVisitor> {
 public:
  bool VisitHeapObjectHeader(HeapObjectHeader* header) {
    if (header->IsMarked()) header->Unmark();
    return true;
  }
};

// Represents snapshots of pages and freelists allocated by the time concurrent
// Unmarker starts.
struct ConcurrentUnmarkerSnapshot {
  std::vector<BasePage*> pages;
  std::vector<FreeList::Block> free_areas;
};

// Prepares snapshot of free blocks for concurrent processing.
class PrepareSnapshotVisitor final
    : private HeapVisitor<PrepareSnapshotVisitor> {
  friend class HeapVisitor<PrepareSnapshotVisitor>;

 public:
  explicit PrepareSnapshotVisitor(RawHeap* heap) : heap_(heap) {}

  ConcurrentUnmarkerSnapshot&& PrepareSnapshot() {
    Traverse(heap_);
    return std::move(snapshot_);
  }

 private:
  bool VisitNormalPageSpace(NormalPageSpace* space) {
    auto& lab = space->linear_allocation_buffer();
    if (lab.size()) {
      snapshot_.free_areas.push_back({lab.start(), lab.size()});
    }
    // TODO(chromium:1029379): Iterating through freelists is computationally
    // expensive for highly fragmented heaps and not locality-friendly. Find a
    // better approach.
    space->free_list().Iterate(
        [this](auto block) { snapshot_.free_areas.push_back(block); });
    return false;
  }
  bool VisitNormalPage(NormalPage* page) {
    snapshot_.pages.push_back(page);
    return true;
  }
  bool VisitLargePage(LargePage* page) {
    snapshot_.pages.push_back(page);
    return true;
  }

 private:
  RawHeap* heap_;
  ConcurrentUnmarkerSnapshot snapshot_;
};

class ConcurrentUnmarkTask final : public JobTask {
 public:
  explicit ConcurrentUnmarkTask(ConcurrentUnmarkerSnapshot&& snapshot)
      : snapshot_(std::move(snapshot)) {}

  void Run(v8::JobDelegate* delegate) final {
    EnsureSorted();
    for (auto* page : snapshot_.pages) {
      if (page->is_large())
        UnmarkLargePage(LargePage::From(page));
      else
        UnmarkNormalPage(NormalPage::From(page));
      if (delegate->ShouldYield()) return;
    }
    is_completed_.store(true, std::memory_order_relaxed);
  }

  size_t GetMaxConcurrency() const final {
    return is_completed_.load(std::memory_order_relaxed) ? 0 : 1;
  }

 private:
  void EnsureSorted() {
    if (sorted_) return;
    // Sort pages.
    std::sort(snapshot_.pages.begin(), snapshot_.pages.end());
    // Sort free blocks.
    std::sort(snapshot_.free_areas.begin(), snapshot_.free_areas.end(),
              [](auto b1, auto b2) { return b1.address < b2.address; });
    current_free_block_ = snapshot_.free_areas.begin();
    sorted_ = true;
  }

  void UnmarkNormalPage(NormalPage* page) {
    static constexpr auto kAtomic = HeapObjectHeader::AccessMode::kAtomic;
    for (Address begin = page->PayloadStart(), end = page->PayloadEnd();
         begin != end;) {
      if (current_free_block_ != snapshot_.free_areas.end() &&
          current_free_block_->address == begin) {
        DCHECK_LT(0u, current_free_block_->size);
        begin += current_free_block_->size;
        ++current_free_block_;
        continue;
      }
      HeapObjectHeader* header = reinterpret_cast<HeapObjectHeader*>(begin);
      if (header->IsMarked<kAtomic>()) header->Unmark<kAtomic>();
      begin += header->GetSize();
    }
  }

  void UnmarkLargePage(LargePage* page) {
    static constexpr auto kAtomic = HeapObjectHeader::AccessMode::kAtomic;
    HeapObjectHeader* header = page->ObjectHeader();
    if (header->IsMarked<kAtomic>()) header->Unmark<kAtomic>();
  }

  ConcurrentUnmarkerSnapshot snapshot_;
  bool sorted_ = false;
  decltype(snapshot_.free_areas)::iterator current_free_block_;
  std::atomic_bool is_completed_{false};
};

}  // namespace

class Unmarker::Impl final {
 public:
  Impl(RawHeap* heap, Platform* platform) : heap_(heap), platform_(platform) {}

  void Start(Config config) {
    if (config == Config::kAtomic) {
      AtomicUnmarkVisitor visitor;
      visitor.Traverse(heap_);
    } else {
      DCHECK_EQ(Config::kConcurrent, config);
      PrepareSnapshotVisitor snapshot_visitor(heap_);
      auto snapshot = snapshot_visitor.PrepareSnapshot();
      job_handle_ = platform_->PostJob(
          TaskPriority::kUserVisible,
          std::make_unique<ConcurrentUnmarkTask>(std::move(snapshot)));
    }
  }

  void Finish() { job_handle_->Join(); }

 private:
  RawHeap* heap_;
  Platform* platform_;
  std::unique_ptr<JobHandle> job_handle_;
};

Unmarker::Unmarker(RawHeap* heap, Platform* platform)
    : impl_(std::make_unique<Impl>(heap, platform)) {}

Unmarker::~Unmarker() = default;

void Unmarker::Start(Config config) { impl_->Start(std::move(config)); }
void Unmarker::Finish() { impl_->Finish(); }

}  // namespace internal
}  // namespace cppgc
