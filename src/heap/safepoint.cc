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

  TimedHistogramScope timer(
      heap_->isolate()->counters()->gc_time_to_safepoint());
  TRACE_GC(heap_->tracer(), GCTracer::Scope::TIME_TO_SAFEPOINT);

  local_heaps_mutex_.Lock();

  barrier_.Arm();
  DCHECK_NULL(LocalHeap::Current());

  int running = 0;

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread()) {
      continue;
    }
    DCHECK(!local_heap->is_main_thread());

    LocalHeap::ThreadState expected = local_heap->state_relaxed();

    while (true) {
      CHECK(expected == LocalHeap::ThreadState::Parked ||
            expected == LocalHeap::ThreadState::Running);
      LocalHeap::ThreadState new_state =
          expected == LocalHeap::ThreadState::Parked
              ? LocalHeap::ThreadState::ParkedSafepoint
              : LocalHeap::ThreadState::SafepointRequested;

      if (local_heap->state_.compare_exchange_strong(expected, new_state)) {
        if (expected == LocalHeap::ThreadState::Running) {
          running++;
        } else {
          CHECK_EQ(expected, LocalHeap::ThreadState::Parked);
          break;
        }
      }
    }
  }

  barrier_.WaitUntilRunningThreadsInSafepoint(running);
}

void GlobalSafepoint::LeaveSafepointScope() {
  DCHECK_GT(active_safepoint_scopes_, 0);
  if (--active_safepoint_scopes_ > 0) return;

  DCHECK_NULL(LocalHeap::Current());

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread()) {
      continue;
    }

    LocalHeap::ThreadState state = local_heap->state_relaxed();
    LocalHeap::ThreadState next;

    if (state == LocalHeap::ThreadState::ParkedSafepoint) {
      next = LocalHeap::ThreadState::Parked;
    } else {
      CHECK_EQ(state, LocalHeap::ThreadState::Safepoint);
      next = LocalHeap::ThreadState::Running;
    }

    LocalHeap::ThreadState expected = state;
    CHECK(local_heap->state_.compare_exchange_strong(expected, next));
  }

  barrier_.Disarm();

  local_heaps_mutex_.Unlock();
}

void GlobalSafepoint::WaitInSafepoint() { barrier_.WaitInSafepoint(); }

void GlobalSafepoint::WaitInUnpark() { barrier_.WaitInUnpark(); }

void GlobalSafepoint::NotifyPark() { barrier_.NotifyPark(); }

void GlobalSafepoint::Barrier::Arm() {
  base::MutexGuard guard(&mutex_);
  DCHECK(!IsArmed());
  armed_ = next_safepoint_id_++;
  if (next_safepoint_id_ == 0) next_safepoint_id_ = 1;
  stopped_ = 0;
}

void GlobalSafepoint::Barrier::Disarm() {
  base::MutexGuard guard(&mutex_);
  DCHECK(IsArmed());
  armed_ = 0;
  stopped_ = 0;
  cv_resume_.NotifyAll();
}

void GlobalSafepoint::Barrier::WaitUntilRunningThreadsInSafepoint(int running) {
  base::MutexGuard guard(&mutex_);
  DCHECK(IsArmed());
  while (stopped_ < running) {
    cv_stopped_.Wait(&mutex_);
  }
  DCHECK_EQ(stopped_, running);
}

void GlobalSafepoint::Barrier::NotifyPark() {
  base::MutexGuard guard(&mutex_);
  CHECK(IsArmed());
  stopped_ += 1;
  cv_stopped_.NotifyOne();
}

void GlobalSafepoint::Barrier::WaitInSafepoint() {
  base::MutexGuard guard(&mutex_);
  CHECK(IsArmed());
  size_t current_safepoint_id = armed_;
  stopped_ += 1;
  cv_stopped_.NotifyOne();

  while (IsSafepointActive(current_safepoint_id)) {
    cv_resume_.Wait(&mutex_);
  }
}

void GlobalSafepoint::Barrier::WaitInUnpark() {
  base::MutexGuard guard(&mutex_);
  size_t current_safepoint_id = armed_;

  while (IsSafepointActive(current_safepoint_id)) {
    cv_resume_.Wait(&mutex_);
  }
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
