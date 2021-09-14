// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/safepoint.h"

#include <atomic>

#include "src/base/logging.h"
#include "src/base/platform/mutex.h"
#include "src/common/globals.h"
#include "src/handles/handles.h"
#include "src/handles/local-handles.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap.h"
#include "src/heap/parked-scope.h"
#include "src/logging/counters-scopes.h"

namespace v8 {
namespace internal {

IsolateSafepoint::IsolateSafepoint(Heap* heap)
    : heap_(heap), local_heaps_head_(nullptr), active_safepoint_scopes_(0) {}

void IsolateSafepoint::EnterSafepointScopeWithTracing(
    StopMainThread stop_main_thread, Isolate* initiator) {
  AcquireToken(SafepointKind::kLocal, initiator,
               initiator->main_thread_local_heap());

  if (++active_safepoint_scopes_ > 1) return;

  TimedHistogramScope timer(
      heap_->isolate()->counters()->gc_time_to_safepoint());
  TRACE_GC(heap_->tracer(), GCTracer::Scope::TIME_TO_SAFEPOINT);

  StopThreads(stop_main_thread);
}

void IsolateSafepoint::EnterSafepointScope(StopMainThread stop_main_thread,
                                           Isolate* initiator) {
  AcquireToken(SafepointKind::kShared, initiator,
               initiator->main_thread_local_heap());

  if (++active_safepoint_scopes_ > 1) return;

  StopThreads(stop_main_thread);
}

void IsolateSafepoint::AcquireToken(SafepointKind safepoint_kind,
                                    Isolate* initiator,
                                    LocalHeap* initiator_local_heap) {
  DCHECK(safepoint_kind == SafepointKind::kLocal ||
         safepoint_kind == SafepointKind::kShared);
  DCHECK_IMPLIES(safepoint_kind == SafepointKind::kLocal,
                 heap_->isolate() == initiator);

  {
    base::MutexGuard guard(&token_mutex_);
    if (token_kind_ == safepoint_kind && token_owner_ == initiator) {
      token_scopes_++;
      return;
    }

    if (token_kind_ == SafepointKind::kNone) {
      DCHECK_NULL(token_owner_);
      token_owner_ = initiator;
      token_kind_ = safepoint_kind;
      token_scopes_ = 1;
      return;
    }
  }

  ParkedScope scope(initiator_local_heap);
  base::MutexGuard guard(&token_mutex_);
  while (token_kind_ != SafepointKind::kNone &&
         (token_kind_ != safepoint_kind || token_owner_ != initiator)) {
    CHECK_NOT_NULL(token_owner_);
    token_cv_.Wait(&token_mutex_);
  }

  token_kind_ = safepoint_kind;
  token_owner_ = initiator;
  token_scopes_++;
}

void IsolateSafepoint::ReleaseToken(Isolate* initiator) {
  base::MutexGuard guard(&token_mutex_);
  CHECK_EQ(token_owner_, initiator);
  token_scopes_--;
  DCHECK_GE(token_scopes_, 0);
  if (token_scopes_ == 0) {
    token_owner_ = nullptr;
    token_kind_ = SafepointKind::kNone;
    token_cv_.NotifyAll();
  }
}

bool IsolateSafepoint::SharedCollectionInProgress() {
  base::MutexGuard guard(&token_mutex_);
  return token_kind_ == SafepointKind::kShared;
}

void IsolateSafepoint::StopThreads(StopMainThread stop_main_thread) {
  local_heaps_mutex_.Lock();

  barrier_.Arm();
  DCHECK_NULL(LocalHeap::Current());

  int running = 0;
  main_thread_safepoint_requested_ = false;

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread() &&
        stop_main_thread == StopMainThread::kNo) {
      continue;
    }

    LocalHeap::ThreadState expected = local_heap->state_relaxed();

    while (true) {
      if (expected == LocalHeap::kSafepointRequested) {
        CHECK(local_heap->is_main_thread());
        running++;
        main_thread_safepoint_requested_ = true;
        break;
      } else if (expected == LocalHeap::kParkedSafepointRequested) {
        CHECK(local_heap->is_main_thread());
        main_thread_safepoint_requested_ = true;
        break;
      } else if (expected == LocalHeap::kSafepoint) {
        CHECK(local_heap->is_main_thread());
        break;
      }

      CHECK(expected == LocalHeap::kParked || expected == LocalHeap::kRunning);

      LocalHeap::ThreadState new_state =
          expected == LocalHeap::kRunning
              ? LocalHeap::kSafepointRequested
              : LocalHeap::kParkedSafepointRequested;

      if (local_heap->state_.compare_exchange_strong(expected, new_state)) {
        if (expected == LocalHeap::kRunning) {
          running++;
        } else {
          CHECK_EQ(expected, LocalHeap::kParked);
        }
        break;
      }
    }
  }

  barrier_.WaitUntilRunningThreadsInSafepoint(running);
}

void IsolateSafepoint::LeaveSafepointScope(StopMainThread stop_main_thread,
                                           Isolate* initiator) {
  DCHECK_GT(active_safepoint_scopes_, 0);
  if (--active_safepoint_scopes_ > 0) {
    ReleaseToken(initiator);
    return;
  }

  DCHECK_NULL(LocalHeap::Current());

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread() &&
        stop_main_thread == StopMainThread::kNo) {
      continue;
    }

    // We transition both ParkedSafepointRequested and Safepoint states to
    // Parked. While this is probably intuitive for ParkedSafepointRequested,
    // this might be surprising for Safepoint though. SafepointSlowPath() will
    // later unpark that thread again. Going through Parked means that a
    // background thread doesn't need to be woken up before the main thread can
    // start the next safepoint.

    LocalHeap::ThreadState next_state =
        local_heap->is_main_thread() && main_thread_safepoint_requested_
            ? LocalHeap::kParkedSafepointRequested
            : LocalHeap::kParked;

    LocalHeap::ThreadState old_state = local_heap->state_.exchange(next_state);
    CHECK(old_state == LocalHeap::kParkedSafepointRequested ||
          old_state == LocalHeap::kSafepoint);
  }

  barrier_.Disarm();

  local_heaps_mutex_.Unlock();

  ReleaseToken(initiator);
}

void IsolateSafepoint::WaitInSafepoint() { barrier_.WaitInSafepoint(); }

void IsolateSafepoint::WaitUntilArmed(LocalHeap* local_heap) {
  barrier_.WaitUntilArmed(local_heap);
}

void IsolateSafepoint::WaitInUnpark() { barrier_.WaitInUnpark(); }

void IsolateSafepoint::NotifyPark() { barrier_.NotifyPark(); }

void IsolateSafepoint::Barrier::Arm() {
  base::MutexGuard guard(&mutex_);
  DCHECK(!IsArmed());
  armed_ = true;
  stopped_ = 0;
  cv_armed_.NotifyAll();
}

void IsolateSafepoint::Barrier::Disarm() {
  base::MutexGuard guard(&mutex_);
  DCHECK(IsArmed());
  armed_ = false;
  stopped_ = 0;
  cv_resume_.NotifyAll();
}

void IsolateSafepoint::Barrier::WaitUntilRunningThreadsInSafepoint(
    int running) {
  base::MutexGuard guard(&mutex_);
  DCHECK(IsArmed());
  while (stopped_ < running) {
    cv_stopped_.Wait(&mutex_);
  }
  DCHECK_EQ(stopped_, running);
}

void IsolateSafepoint::Barrier::NotifyPark() {
  base::MutexGuard guard(&mutex_);
  CHECK(IsArmed());
  stopped_++;
  cv_stopped_.NotifyOne();
}

void IsolateSafepoint::Barrier::WaitInSafepoint() {
  base::MutexGuard guard(&mutex_);
  CHECK(IsArmed());
  stopped_++;
  cv_stopped_.NotifyOne();

  while (IsArmed()) {
    cv_resume_.Wait(&mutex_);
  }
}

void IsolateSafepoint::Barrier::WaitUntilArmed(LocalHeap* local_heap) {
  base::MutexGuard guard(&mutex_);
  CHECK(local_heap->is_main_thread());

  while (!IsArmed()) {
    cv_armed_.Wait(&mutex_);
  }
}

void IsolateSafepoint::Barrier::WaitInUnpark() {
  base::MutexGuard guard(&mutex_);

  while (IsArmed()) {
    cv_resume_.Wait(&mutex_);
  }
}

bool IsolateSafepoint::ContainsLocalHeap(LocalHeap* local_heap) {
  base::MutexGuard guard(&local_heaps_mutex_);
  LocalHeap* current = local_heaps_head_;

  while (current) {
    if (current == local_heap) return true;
    current = current->next_;
  }

  return false;
}

bool IsolateSafepoint::ContainsAnyLocalHeap() {
  base::MutexGuard guard(&local_heaps_mutex_);
  return local_heaps_head_ != nullptr;
}

void IsolateSafepoint::Iterate(RootVisitor* visitor) {
  DCHECK(IsActive());
  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    current->handles()->Iterate(visitor);
  }
}

SafepointScope::SafepointScope(Heap* heap, Isolate* initiator)
    : safepoint_(heap->safepoint()),
      initiator_(initiator ? initiator : heap->isolate()) {
  safepoint_->EnterSafepointScopeWithTracing(
      IsolateSafepoint::StopMainThread::kNo, initiator_);
}

SafepointScope::~SafepointScope() {
  safepoint_->LeaveSafepointScope(IsolateSafepoint::StopMainThread::kNo,
                                  initiator_);
}

}  // namespace internal
}  // namespace v8
