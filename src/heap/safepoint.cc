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

void IsolateSafepoint::EnterSafepointScope(AllowLocalCollection allow_local) {
  // Safepoints need to be initiated on the main thread.
  DCHECK_EQ(ThreadId::Current(), heap_->isolate()->thread_id());
  DCHECK_NULL(LocalHeap::Current());

  LockMutex(heap_->isolate()->main_thread_local_heap(), allow_local);
  if (++active_safepoint_scopes_ > 1) return;

  TimedHistogramScope timer(
      heap_->isolate()->counters()->gc_time_to_safepoint());
  TRACE_GC(heap_->tracer(), GCTracer::Scope::TIME_TO_SAFEPOINT);

  barrier_.Arm();
  StopThreads(StopMainThread::kNo, heap_->isolate()->main_thread_local_heap());
}

void IsolateSafepoint::EnterSafepointScopeFromExternalThread(
    Isolate* initiator) {
  LockMutex(initiator->main_thread_local_heap(), AllowLocalCollection::kYes);
  CHECK_EQ(active_safepoint_scopes_.exchange(1), 0);

  barrier_.Arm();
  StopThreads(StopMainThread::kYes, initiator->main_thread_local_heap());
}

void IsolateSafepoint::StopThreads(StopMainThread stop_main_thread,
                                   LocalHeap* local_heap) {
  int running = 0;

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread() &&
        stop_main_thread == StopMainThread::kNo) {
      continue;
    }

    LocalHeap::ThreadState old_state =
        local_heap->state_.fetch_or(LocalHeap::kSafepointRequested);

    fprintf(stderr,
            "[isolate %p] %s: %s thread %p state: add kSafepointRequested.\n",
            heap_->isolate(), __FUNCTION__,
            local_heap->is_main_thread() ? "main" : "background", local_heap);

    if (LocalHeap::IsRunning(old_state)) running++;
    CHECK_IMPLIES(old_state & LocalHeap::kCollectionRequested,
                  local_heap->is_main_thread());
    CHECK(!(old_state & LocalHeap::kSafepointRequested));
  }

  barrier_.WaitUntilRunningThreadsInSafepoint(running);
}

void IsolateSafepoint::LockMutex(LocalHeap* local_heap,
                                 AllowLocalCollection allow_local) {
  if (!local_heaps_mutex_.TryLock()) {
    ParkedScope scope(local_heap, allow_local);
    local_heaps_mutex_.Lock();
  }
}

void IsolateSafepoint::LeaveSafepointScopeFromExternalThread() {
  local_heaps_mutex_.AssertHeld();
  CHECK_EQ(active_safepoint_scopes_.exchange(0), 1);
  ResumeThreads(StopMainThread::kYes);
  barrier_.Disarm();
  UnlockMutex();
}

void IsolateSafepoint::LeaveSafepointScope() {
  local_heaps_mutex_.AssertHeld();
  DCHECK_GT(active_safepoint_scopes_, 0);

  if (--active_safepoint_scopes_ == 0) {
    ResumeThreads(StopMainThread::kNo);
    barrier_.Disarm();
  }

  UnlockMutex();
}

void IsolateSafepoint::ResumeThreads(StopMainThread stop_main_thread) {
  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread() &&
        stop_main_thread == StopMainThread::kNo) {
      continue;
    }

    // Remove kSafepointRequested flag.
    LocalHeap::ThreadState old_state =
        local_heap->state_.fetch_and(~LocalHeap::kSafepointRequested);

    fprintf(
        stderr,
        "[isolate %p] %s: %s thread %p state: remove kSafepointRequested.\n",
        heap_->isolate(), __FUNCTION__,
        local_heap->is_main_thread() ? "main" : "background", local_heap);

    CHECK(LocalHeap::IsParked(old_state));
    CHECK(old_state & LocalHeap::kSafepointRequested);
    CHECK_IMPLIES(old_state & LocalHeap::kCollectionRequested,
                  local_heap->is_main_thread());
  }
}

void IsolateSafepoint::UnlockMutex() { local_heaps_mutex_.Unlock(); }

void IsolateSafepoint::WaitInSafepoint() { barrier_.WaitInSafepoint(); }

void IsolateSafepoint::WaitUntilArmed(LocalHeap* local_heap) {
  barrier_.WaitUntilArmed(local_heap);
}

void IsolateSafepoint::WaitInUnpark() { barrier_.WaitInUnpark(); }

void IsolateSafepoint::NotifyPark() { barrier_.NotifyPark(); }

void IsolateSafepoint::AssertActive() { local_heaps_mutex_.AssertHeld(); }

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
  base::RecursiveMutexGuard guard(&local_heaps_mutex_);
  LocalHeap* current = local_heaps_head_;

  while (current) {
    if (current == local_heap) return true;
    current = current->next_;
  }

  return false;
}

bool IsolateSafepoint::ContainsAnyLocalHeap() {
  base::RecursiveMutexGuard guard(&local_heaps_mutex_);
  return local_heaps_head_ != nullptr;
}

void IsolateSafepoint::Iterate(RootVisitor* visitor) {
  AssertActive();
  for (LocalHeap* current = local_heaps_head_; current;
       current = current->next_) {
    current->handles()->Iterate(visitor);
  }
}

SafepointScope::SafepointScope(Heap* heap, AllowLocalCollection allow_local)
    : safepoint_(heap->safepoint()) {
  safepoint_->EnterSafepointScope(allow_local);
}

SafepointScope::~SafepointScope() { safepoint_->LeaveSafepointScope(); }

}  // namespace internal
}  // namespace v8
