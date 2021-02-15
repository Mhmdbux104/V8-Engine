// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_
#define V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_

#include "include/cppgc/internal/process-heap-state.h"
#include "include/cppgc/process-heap-state.h"
#include "src/base/platform/mutex.h"
#include "src/heap/cppgc/stats-collector.h"

namespace cppgc {
namespace internal {

extern v8::base::LazyMutex g_process_mutex;

class ProcessHeapStateUpdater {
 public:
  // Allocation observer implementation for heaps should register to contribute
  // to ProcessHeapState. The heap is responsible for allocating and registering
  // the obsrever impl with its stats collector.
  class AllocationObserverImpl final
      : public StatsCollector::AllocationObserver {
   public:
    void AllocatedObjectSizeIncreased(size_t bytes) final {
      ProcessHeapStateUpdater::IncreaseTotalAllocatedObjectSize(bytes);
      object_size_changes_since_last_reset_ += bytes;
    }

    void AllocatedObjectSizeDecreased(size_t bytes) final {
      ProcessHeapStateUpdater::DecreaseTotalAllocatedObjectSize(bytes);
      object_size_changes_since_last_reset_ -= bytes;
    }

    void ResetAllocatedObjectSize(size_t bytes) final {
      ProcessHeapStateUpdater::DecreaseTotalAllocatedObjectSize(
          object_size_changes_since_last_reset_);
      ProcessHeapStateUpdater::IncreaseTotalAllocatedObjectSize(bytes);
      object_size_changes_since_last_reset_ = bytes;
    }

    void AllocatedSizeIncreased(size_t bytes) final {
      ProcessHeapStateUpdater::IncreaseTotalAllocatedSpace(bytes);
    }

    void AllocatedSizeDecreased(size_t bytes) final {
      ProcessHeapStateUpdater::DecreaseTotalAllocatedSpace(bytes);
    }

   private:
    size_t object_size_changes_since_last_reset_ = 0;
  };

  // For cppgc::ProcessHeapState
  static void IncreaseTotalAllocatedObjectSize(size_t delta) {
    ::cppgc::ProcessHeapState::total_allocated_object_size_.fetch_add(
        delta, std::memory_order_relaxed);
  }
  static void DecreaseTotalAllocatedObjectSize(size_t delta) {
    ::cppgc::ProcessHeapState::total_allocated_object_size_.fetch_sub(
        delta, std::memory_order_relaxed);
  }
  static void IncreaseTotalAllocatedSpace(size_t delta) {
    ::cppgc::ProcessHeapState::total_allocated_space_.fetch_add(
        delta, std::memory_order_relaxed);
  }
  static void DecreaseTotalAllocatedSpace(size_t delta) {
    ::cppgc::ProcessHeapState::total_allocated_space_.fetch_sub(
        delta, std::memory_order_relaxed);
  }

  // For cppgc::internal::ProcessHeapState
  static void EnterIncrementalOrConcurrentMarking() {
    ProcessHeapState::concurrent_marking_flag_.Enter();
  }
  static void ExitIncrementalOrConcurrentMarking() {
    ProcessHeapState::concurrent_marking_flag_.Exit();
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_
