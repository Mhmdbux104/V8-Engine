// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-growing.h"

#include <memory>

#include "include/cppgc/platform.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/stats-collector.h"
#include "src/heap/cppgc/task-handle.h"

namespace cppgc {
namespace internal {

class HeapGrowing::HeapGrowingImpl final
    : public StatsCollector::AllocationObserver {
 public:
  HeapGrowingImpl(Heap*, StatsCollector*, cppgc::Heap::ResourceConstraints,
                  cppgc::Heap::StackSupport);
  ~HeapGrowingImpl();

  HeapGrowingImpl(const HeapGrowingImpl&) = delete;
  HeapGrowingImpl& operator=(const HeapGrowingImpl&) = delete;

  void AllocatedObjectSizeIncreased(size_t) final;
  // Only trigger GC on growing.
  void AllocatedObjectSizeDecreased(size_t) final {}
  void ResetAllocatedObjectSize(size_t) final;

 private:
  class GCTask final : public cppgc::Task {
   public:
    static SingleThreadedHandle Post(Heap* heap,
                                     HeapGrowing::HeapGrowingImpl* growing,
                                     cppgc::TaskRunner* runner) {
      auto task =
          std::make_unique<HeapGrowing::HeapGrowingImpl::GCTask>(heap, growing);
      auto handle = task->GetHandle();
      runner->PostNonNestableTask(std::move(task));
      return handle;
    }

    GCTask(Heap* heap, HeapGrowing::HeapGrowingImpl* growing)
        : heap_(heap), growing_(growing) {}

   private:
    void Run() final {
      if (handle_.IsCanceled() || !growing_->NeedsGC()) return;

      heap_->CollectGarbage(Heap::GCConfig::PreciseAtomicConfig());
    }

    SingleThreadedHandle GetHandle() { return handle_; }

    Heap* heap_;
    HeapGrowingImpl* growing_;
    SingleThreadedHandle handle_;
  };

  void ConfigureLimit(size_t allocated_object_size);

  bool NeedsGC() const;

  void GCWithoutStack();

  Heap* heap_;
  StatsCollector* stats_collector_;

  // size_t initial_heap_size_ = 8 * kMB;
  cppgc::Heap::StackSupport stack_support_;

  // Allow 50% growing by default.
  double growing_factor_ = 1.5;
  // Allow 1 MB heap by default;
  size_t initial_heap_size_ = 1 * kMB;
  size_t limit_;

  SingleThreadedHandle gc_task_handle_;
};

HeapGrowing::HeapGrowingImpl::HeapGrowingImpl(
    Heap* heap, StatsCollector* stats_collector,
    cppgc::Heap::ResourceConstraints constraints,
    cppgc::Heap::StackSupport stack_support)
    : heap_(heap),
      stats_collector_(stats_collector),
      stack_support_(stack_support) {
  if (constraints.initial_heap_size > 0) {
    initial_heap_size_ = constraints.initial_heap_size;
  }
  if (constraints.fixed_growing_factor != 0) {
    growing_factor_ = constraints.fixed_growing_factor;
  }
  ConfigureLimit(0);
  stats_collector->RegisterObserver(this);
}

HeapGrowing::HeapGrowingImpl::~HeapGrowingImpl() {
  if (gc_task_handle_) {
    gc_task_handle_.Cancel();
  }
  stats_collector_->UnregisterObserver(this);
}

bool HeapGrowing::HeapGrowingImpl::NeedsGC() const {
  return stats_collector_->allocated_object_size() > limit_;
}

void HeapGrowing::HeapGrowingImpl::AllocatedObjectSizeIncreased(size_t) {
  if (NeedsGC()) {
    if (stack_support_ ==
        cppgc::Heap::StackSupport::kSupportsConservativeStackScan) {
      heap_->CollectGarbage();
    } else {
      if (heap_->platform()
              ->GetForegroundTaskRunner()
              ->NonNestableTasksEnabled()) {
        gc_task_handle_ = GCTask::Post(
            heap_, this, heap_->platform()->GetForegroundTaskRunner().get());
      }
    }
  }
}

void HeapGrowing::HeapGrowingImpl::ResetAllocatedObjectSize(
    size_t allocated_object_size) {
  ConfigureLimit(allocated_object_size);
}

void HeapGrowing::HeapGrowingImpl::ConfigureLimit(
    size_t allocated_object_size) {
  if (allocated_object_size > initial_heap_size_) {
    limit_ = static_cast<size_t>(static_cast<double>(allocated_object_size) *
                                 growing_factor_);
  }
}

HeapGrowing::HeapGrowing(Heap* heap, StatsCollector* stats_collector,
                         cppgc::Heap::ResourceConstraints constraints,
                         cppgc::Heap::StackSupport stack_support)
    : impl_(std::make_unique<HeapGrowing::HeapGrowingImpl>(
          heap, stats_collector, constraints, stack_support)) {}

HeapGrowing::~HeapGrowing() = default;

}  // namespace internal
}  // namespace cppgc
