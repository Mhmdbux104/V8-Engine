// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/safepoint.h"

#include <atomic>

#include "src/base/logging.h"
#include "src/handles/handles.h"
#include "src/handles/local-handles.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap.h"

namespace v8 {
namespace internal {

GlobalSafepoint::GlobalSafepoint(Heap* heap)
    : heap_(heap), local_heaps_head_(nullptr), active_safepoint_scopes_(0) {}

void GlobalSafepoint::EnterSafepointScope() {
  if (++active_safepoint_scopes_ > 1) return;

  if (FLAG_trace_safepoint)
    fprintf(stderr, "GlobalSafepoint::EnterSafepointScope\n");

  TimedHistogramScope timer(
      heap_->isolate()->counters()->gc_time_to_safepoint());
  TRACE_GC(heap_->tracer(), GCTracer::Scope::TIME_TO_SAFEPOINT);

  local_heaps_mutex_.Lock();

  barrier_.Arm();
  DCHECK_NULL(LocalHeap::Current());

  if (FLAG_trace_safepoint)
    fprintf(stderr, "GlobalSafepoint::EnterSafepointScope: StopThreads\n");

  StopThreads();

  if (FLAG_trace_safepoint)
    fprintf(stderr, "GlobalSafepoint::EnterSafepointScope: Done\n");
}

void GlobalSafepoint::StopThreads() {
  int running = 0;

  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    if (current->is_main_thread()) {
      continue;
    }
    DCHECK(!current->is_main_thread());

    LocalHeap::ThreadState expected =
        current->state_.load(std::memory_order_relaxed);

    while (true) {
      CHECK(expected == LocalHeap::ThreadState::Parked ||
            expected == LocalHeap::ThreadState::Running);
      LocalHeap::ThreadState new_state =
          expected == LocalHeap::ThreadState::Parked
              ? LocalHeap::ThreadState::ParkedSafepoint
              : LocalHeap::ThreadState::SafepointRequested;

      if (current->state_.compare_exchange_strong(expected, new_state)) {
        if (expected == LocalHeap::ThreadState::Running) running++;
        break;
      }
    }
  }

  barrier_.WaitUntilRunningThreadsStopped(running);
}

bool GlobalSafepoint::AllThreadsInSafepoint(int index) {
  bool all_in_safepoint = true;
  bool verbose = FLAG_trace_safepoint && (index % 10'000'000 == 0);

  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    if (current->is_main_thread()) {
      continue;
    }
    DCHECK(!current->is_main_thread());

    LocalHeap::ThreadState expected = LocalHeap::ThreadState::Parked;
    current->state_.compare_exchange_strong(
        expected, LocalHeap::ThreadState::ParkedSafepoint);

    if (!LocalHeap::InSafepoint(expected)) {
      if (verbose) {
        fprintf(stderr, "LocalHeap(%d, %p, %d) is still in state %d\n",
                current->idx_, current, current->thread_id_,
                static_cast<int>(expected));
      }

      all_in_safepoint = false;
    } else if (verbose) {
      fprintf(stderr, "LocalHeap(%d, %p, %d) already in safepoint %d\n",
              current->idx_, current, current->thread_id_,
              static_cast<int>(expected));
    }
  }

  return all_in_safepoint;
}

void GlobalSafepoint::LeaveSafepointScope() {
  DCHECK_GT(active_safepoint_scopes_, 0);
  if (--active_safepoint_scopes_ > 0) return;

  if (FLAG_trace_safepoint)
    fprintf(stderr, "GlobalSafepoint::LeaveSafepointScope\n");

  DCHECK_NULL(LocalHeap::Current());

  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    if (current->is_main_thread()) {
      continue;
    }

    LocalHeap::ThreadState state =
        current->state_.load(std::memory_order_relaxed);
    LocalHeap::ThreadState next;

    if (state == LocalHeap::ThreadState::ParkedSafepoint) {
      next = LocalHeap::ThreadState::Parked;
    } else {
      CHECK_EQ(state, LocalHeap::ThreadState::Safepoint);
      next = LocalHeap::ThreadState::Running;
    }

    LocalHeap::ThreadState expected = state;
    CHECK(current->state_.compare_exchange_strong(expected, next));
  }

  barrier_.Disarm();

  local_heaps_mutex_.Unlock();
}

void GlobalSafepoint::WaitInSafepoint(LocalHeap* local_heap) {
  barrier_.WaitSafepoint(local_heap);
}

void GlobalSafepoint::WaitInUnpark(LocalHeap* local_heap) {
  barrier_.WaitUnpark(local_heap);
}

void GlobalSafepoint::NotifyPark(LocalHeap* local_heap) {
  barrier_.NotifyPark(local_heap);
}

void GlobalSafepoint::Barrier::Arm() {
  base::MutexGuard guard(&mutex_);
  CHECK_EQ(armed_, 0);
  armed_ = ++counter_;
  stopped_ = 0;
  if (FLAG_trace_safepoint) fprintf(stderr, "Barrier::Arm(%d)\n", armed_);
}

void GlobalSafepoint::Barrier::Disarm() {
  base::MutexGuard guard(&mutex_);
  CHECK_NE(armed_, 0);
  armed_ = 0;
  stopped_ = 0;
  cv_resume_.NotifyAll();
  if (FLAG_trace_safepoint) fprintf(stderr, "Barrier::Disarm\n");
}

void GlobalSafepoint::Barrier::WaitUntilRunningThreadsStopped(int running) {
  base::MutexGuard guard(&mutex_);
  CHECK_NE(armed_, 0);
  while (stopped_ < running) {
    cv_stopped_.Wait(&mutex_);
  }
}

void GlobalSafepoint::Barrier::NotifyPark(LocalHeap* local_heap) {
  base::MutexGuard guard(&mutex_);
  stopped_ += 1;
  if (FLAG_trace_safepoint)
    fprintf(stderr, "LocalHeap(%d): Barrier::NotifyPark(%d)\n",
            local_heap->idx_, armed_);
  cv_stopped_.NotifyOne();
}

void GlobalSafepoint::Barrier::WaitSafepoint(LocalHeap* local_heap) {
  base::MutexGuard guard(&mutex_);
  int cnt = armed_;
  CHECK_NE(armed_, 0);
  stopped_ += 1;
  cv_stopped_.NotifyOne();

  if (FLAG_trace_safepoint)
    fprintf(stderr, "LocalHeap(%d): Barrier::WaitSafepoint(%d)\n",
            local_heap->idx_, cnt);
  while (armed_ != 0 && armed_ == cnt) {
    cv_resume_.Wait(&mutex_);
  }
  if (FLAG_trace_safepoint)
    fprintf(stderr, "LocalHeap(%d): Barrier::WaitSafepoint(%d) resume\n",
            local_heap->idx_, cnt);
}

void GlobalSafepoint::Barrier::WaitUnpark(LocalHeap* local_heap) {
  base::MutexGuard guard(&mutex_);
  int cnt = armed_;

  if (FLAG_trace_safepoint)
    fprintf(stderr, "LocalHeap(%d): Barrier::WaitUnpark(%d)\n",
            local_heap->idx_, cnt);
  while (armed_ != 0 && armed_ == cnt) {
    cv_resume_.Wait(&mutex_);
  }
  if (FLAG_trace_safepoint)
    fprintf(stderr, "LocalHeap(%d): Barrier::WaitUnpark(%d) resume\n",
            local_heap->idx_, cnt);
}

SafepointScope::SafepointScope(Heap* heap) : safepoint_(heap->safepoint()) {
  safepoint_->EnterSafepointScope();
}

SafepointScope::~SafepointScope() { safepoint_->LeaveSafepointScope(); }

bool GlobalSafepoint::ContainsLocalHeap(LocalHeap* local_heap) {
  base::MutexGuard guard(&local_heaps_mutex_);
  LocalHeap* current = local_heaps_head_;

  while (current) {
    if (current == local_heap) return true;
    current = current->next_;
  }

  return false;
}

bool GlobalSafepoint::ContainsAnyLocalHeap() {
  base::MutexGuard guard(&local_heaps_mutex_);
  return local_heaps_head_ != nullptr;
}

void GlobalSafepoint::Iterate(RootVisitor* visitor) {
  DCHECK(IsActive());
  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    current->handles()->Iterate(visitor);
  }
}

}  // namespace internal
}  // namespace v8
