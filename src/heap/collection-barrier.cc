// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/collection-barrier.h"

#include "src/base/platform/time.h"
#include "src/common/globals.h"
#include "src/execution/isolate.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap.h"
#include "src/heap/parked-scope.h"

namespace v8 {
namespace internal {

bool CollectionBarrier::CollectionRequested() {
  LocalHeap* main_thread_local_heap =
      heap_->isolate()->main_thread_local_heap();
  LocalHeap::ThreadState state = main_thread_local_heap->state_relaxed();

  return state == LocalHeap::kCollectionRequested;
}

void CollectionBarrier::NotifyShutdownRequested() {
  base::MutexGuard guard(&mutex_);
  shutdown_requested_ = true;
  cv_wakeup_.NotifyAll();
}

void CollectionBarrier::NotifyMainThreadParked() {
  base::MutexGuard guard(&mutex_);
  cv_wakeup_.NotifyAll();
}

void CollectionBarrier::ResumeThreadsAwaitingCollection() {
  LocalHeap* main_thread_local_heap =
      heap_->isolate()->main_thread_local_heap();

  LocalHeap::ThreadState main_thread_old_state =
      main_thread_local_heap->state_relaxed();

  LocalHeap::ThreadState main_thread_next_state =
      main_thread_old_state == LocalHeap::kParked ? LocalHeap::kParked
                                                  : LocalHeap::kRunning;

  CHECK(main_thread_local_heap->state_.compare_exchange_strong(
      main_thread_old_state, main_thread_next_state));

  base::MutexGuard guard(&mutex_);
  cv_wakeup_.NotifyAll();
}

class BackgroundCollectionInterruptTask : public CancelableTask {
 public:
  explicit BackgroundCollectionInterruptTask(Heap* heap)
      : CancelableTask(heap->isolate()), heap_(heap) {}

  ~BackgroundCollectionInterruptTask() override = default;
  BackgroundCollectionInterruptTask(const BackgroundCollectionInterruptTask&) =
      delete;
  BackgroundCollectionInterruptTask& operator=(
      const BackgroundCollectionInterruptTask&) = delete;

 private:
  // v8::internal::CancelableTask overrides.
  void RunInternal() override { heap_->CheckCollectionRequested(); }

  Heap* heap_;
};

bool CollectionBarrier::AwaitCollectionBackground(LocalHeap* local_heap) {
  ParkedScope scope(local_heap);
  base::MutexGuard guard(&mutex_);

  LocalHeap* main_thread_local_heap =
      heap_->isolate()->main_thread_local_heap();
  LocalHeap::ThreadState state;

  while ((state = main_thread_local_heap->state_relaxed()) ==
         LocalHeap::kCollectionRequested) {
    if (shutdown_requested_) return false;
    cv_wakeup_.Wait(&mutex_);
  }

  return state != LocalHeap::kParkedCollectionRequested;
}

void CollectionBarrier::StopTimeToCollectionTimer() {
  LocalHeap* main_thread_local_heap =
      heap_->isolate()->main_thread_local_heap();

  LocalHeap::ThreadState main_thread_state =
      main_thread_local_heap->state_relaxed();
  CHECK(main_thread_state == LocalHeap::kParked ||
        main_thread_state == LocalHeap::kRunning ||
        main_thread_state == LocalHeap::kCollectionRequested);

  if (main_thread_state == LocalHeap::kCollectionRequested) {
    base::MutexGuard guard(&mutex_);
    // The first background thread that requests the GC, starts the timer first
    // and only then parks itself. Since we are in a safepoint here, the timer
    // is always initialized here already.
    if (!timer_.IsStarted()) return;
    base::TimeDelta delta = timer_.Elapsed();
    TRACE_EVENT_INSTANT1(TRACE_DISABLED_BY_DEFAULT("v8.gc"),
                         "V8.GC.TimeToCollectionOnBackground",
                         TRACE_EVENT_SCOPE_THREAD, "duration",
                         delta.InMillisecondsF());
    heap_->isolate()
        ->counters()
        ->gc_time_to_collection_on_background()
        ->AddTimedSample(delta);
    timer_.Stop();
  }
}

void CollectionBarrier::ActivateStackGuardAndPostTask() {
  Isolate* isolate = heap_->isolate();
  ExecutionAccess access(isolate);
  isolate->stack_guard()->RequestGC();
  auto taskrunner = V8::GetCurrentPlatform()->GetForegroundTaskRunner(
      reinterpret_cast<v8::Isolate*>(isolate));
  taskrunner->PostTask(
      std::make_unique<BackgroundCollectionInterruptTask>(heap_));
}

}  // namespace internal
}  // namespace v8
