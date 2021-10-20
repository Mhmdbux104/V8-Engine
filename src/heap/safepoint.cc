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
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

IsolateSafepoint::IsolateSafepoint(Heap* heap)
    : heap_(heap), local_heaps_head_(nullptr), active_safepoint_scopes_(0) {}

void IsolateSafepoint::EnterSafepointScope(
    LocalHeap::AllowLocalCollection allow_local) {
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
  LockMutex(initiator->main_thread_local_heap(),
            LocalHeap::AllowLocalCollection::kNo);
  CHECK_EQ(active_safepoint_scopes_.exchange(1), 0);

  barrier_.Arm();
  StopThreads(StopMainThread::kYes, initiator->main_thread_local_heap());
}

void IsolateSafepoint::StopThreads(StopMainThread stop_main_thread,
                                   LocalHeap* local_heap) {
  int running = 0;

  // There needs to be at least one LocalHeap for the main thread.
  DCHECK_NOT_NULL(local_heaps_head_);

  for (LocalHeap* local_heap = local_heaps_head_; local_heap;
       local_heap = local_heap->next_) {
    if (local_heap->is_main_thread() &&
        stop_main_thread == StopMainThread::kNo) {
      continue;
    }

    const LocalHeap::ThreadState old_state =
        local_heap->state_.SetSafepointRequested();

    if (old_state.IsRunning()) running++;
    CHECK_IMPLIES(old_state.IsCollectionRequested(),
                  local_heap->is_main_thread());
    CHECK(!old_state.IsSafepointRequested());
  }

  barrier_.WaitUntilRunningThreadsInSafepoint(running);
}

void IsolateSafepoint::LockMutex(LocalHeap* local_heap,
                                 LocalHeap::AllowLocalCollection allow_local) {
  if (!local_heaps_mutex_.TryLock()) {
    if (allow_local == LocalHeap::AllowLocalCollection::kYes) {
      ParkedScope scope(local_heap);
      local_heaps_mutex_.Lock();
    } else {
      ParkedScopeWithoutLocalGC scope(local_heap);
      local_heaps_mutex_.Lock();
    }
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

    const LocalHeap::ThreadState old_state =
        local_heap->state_.ClearSafepointRequested();

    CHECK(old_state.IsParked());
    CHECK(old_state.IsSafepointRequested());
    CHECK_IMPLIES(old_state.IsCollectionRequested(),
                  local_heap->is_main_thread());
  }
}

void IsolateSafepoint::UnlockMutex() { local_heaps_mutex_.Unlock(); }

void IsolateSafepoint::WaitInSafepoint() { barrier_.WaitInSafepoint(); }

void IsolateSafepoint::WaitInUnpark() { barrier_.WaitInUnpark(); }

void IsolateSafepoint::NotifyPark() { barrier_.NotifyPark(); }

void IsolateSafepoint::Barrier::Arm() {
  base::MutexGuard guard(&mutex_);
  DCHECK(!IsArmed());
  armed_ = true;
  stopped_ = 0;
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

SafepointScope::SafepointScope(Heap* heap) : safepoint_(heap->safepoint()) {
  safepoint_->EnterSafepointScope(LocalHeap::AllowLocalCollection::kYes);
}

SafepointScope::~SafepointScope() { safepoint_->LeaveSafepointScope(); }

SafepointScopeWithoutLocalGC::SafepointScopeWithoutLocalGC(Heap* heap)
    : safepoint_(heap->safepoint()) {
  safepoint_->EnterSafepointScope(LocalHeap::AllowLocalCollection::kNo);
}

SafepointScopeWithoutLocalGC::~SafepointScopeWithoutLocalGC() {
  safepoint_->LeaveSafepointScope();
}

GlobalSafepoint::GlobalSafepoint(Isolate* isolate) : isolate_(isolate) {}

void GlobalSafepoint::AppendClient(Isolate* client) {
  base::MutexGuard guard(&clients_mutex_);

  DCHECK_NULL(client->prev_client_isolate_);
  DCHECK_NULL(client->next_client_isolate_);
  DCHECK_NE(clients_head_, client);

  if (clients_head_) {
    clients_head_->prev_client_isolate_ = client;
  }

  client->prev_client_isolate_ = nullptr;
  client->next_client_isolate_ = clients_head_;

  clients_head_ = client;
  client->shared_isolate_ = isolate_;
}

void GlobalSafepoint::RemoveClient(Isolate* client) {
  DCHECK_EQ(client->heap()->gc_state(), Heap::TEAR_DOWN);
  ParkedMutexGuardWithoutLocalGC guard(client->main_thread_local_heap(),
                                       &clients_mutex_);

  if (client->next_client_isolate_) {
    client->next_client_isolate_->prev_client_isolate_ =
        client->prev_client_isolate_;
  }

  if (client->prev_client_isolate_) {
    client->prev_client_isolate_->next_client_isolate_ =
        client->next_client_isolate_;
  } else {
    DCHECK_EQ(clients_head_, client);
    clients_head_ = client->next_client_isolate_;
  }

  client->shared_isolate_ = nullptr;
}

void GlobalSafepoint::AssertNoClients() { DCHECK_NULL(clients_head_); }

void GlobalSafepoint::EnterGlobalSafepointScope(Isolate* initiator) {
  if (!clients_mutex_.TryLock()) {
    ParkedScopeWithoutLocalGC parked_scope(initiator->main_thread_local_heap());
    clients_mutex_.Lock();
  }

  IterateClientIsolates([this, initiator](Isolate* client) {
    Heap* client_heap = client->heap();

    if (initiator == client) {
      client_heap->safepoint()->EnterSafepointScope(
          LocalHeap::AllowLocalCollection::kNo);
    } else {
      client_heap->safepoint()->EnterSafepointScopeFromExternalThread(
          initiator);
    }

    USE(this);
    DCHECK_EQ(client->shared_isolate(), isolate_);
    DCHECK(client_heap->deserialization_complete());
  });
}

void GlobalSafepoint::LeaveGlobalSafepointScope(Isolate* initiator) {
  IterateClientIsolates([initiator](Isolate* client) {
    Heap* client_heap = client->heap();

    if (initiator == client) {
      client_heap->safepoint()->LeaveSafepointScope();
    } else {
      client_heap->safepoint()->LeaveSafepointScopeFromExternalThread();
    }
  });

  clients_mutex_.Unlock();
}

GlobalSafepointScope::GlobalSafepointScope(Isolate* initiator)
    : initiator_(initiator), shared_isolate_(initiator->shared_isolate()) {
  shared_isolate_->global_safepoint()->EnterGlobalSafepointScope(initiator_);
}

GlobalSafepointScope::~GlobalSafepointScope() {
  shared_isolate_->global_safepoint()->LeaveGlobalSafepointScope(initiator_);
}

}  // namespace internal
}  // namespace v8
