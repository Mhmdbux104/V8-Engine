// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/local-heap.h"

#include <atomic>
#include <memory>

#include "src/base/logging.h"
#include "src/base/platform/mutex.h"
#include "src/common/globals.h"
#include "src/execution/isolate.h"
#include "src/handles/local-handles.h"
#include "src/heap/collection-barrier.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap-write-barrier.h"
#include "src/heap/local-heap-inl.h"
#include "src/heap/marking-barrier.h"
#include "src/heap/parked-scope.h"
#include "src/heap/safepoint.h"

namespace v8 {
namespace internal {

namespace {
thread_local LocalHeap* current_local_heap = nullptr;
}  // namespace

LocalHeap* LocalHeap::Current() { return current_local_heap; }

#ifdef DEBUG
void LocalHeap::VerifyCurrent() {
  LocalHeap* current = LocalHeap::Current();

  if (is_main_thread())
    DCHECK_NULL(current);
  else
    DCHECK_EQ(current, this);
}
#endif

LocalHeap::LocalHeap(Heap* heap, ThreadKind kind,
                     std::unique_ptr<PersistentHandles> persistent_handles)
    : heap_(heap),
      is_main_thread_(kind == ThreadKind::kMain),
      shutdown_requested_(false),
      state_(kParked),
      allocation_failed_(false),
      main_thread_parked_(false),
      prev_(nullptr),
      next_(nullptr),
      handles_(new LocalHandles),
      persistent_handles_(std::move(persistent_handles)),
      marking_barrier_(new MarkingBarrier(this)),
      old_space_allocator_(this, heap->old_space()) {
  heap_->safepoint()->AddLocalHeap(this, [this] {
    if (!is_main_thread()) {
      WriteBarrier::SetForThread(marking_barrier_.get());
      if (heap_->incremental_marking()->IsMarking()) {
        marking_barrier_->Activate(
            heap_->incremental_marking()->IsCompacting());
      }
    }
  });

  if (persistent_handles_) {
    persistent_handles_->Attach(this);
  }
  DCHECK_NULL(current_local_heap);
  if (!is_main_thread()) current_local_heap = this;
}

LocalHeap::~LocalHeap() {
  // Park thread since removing the local heap could block.
  EnsureParkedBeforeDestruction();

  heap_->safepoint()->RemoveLocalHeap(this, [this] {
    old_space_allocator_.FreeLinearAllocationArea();

    if (!is_main_thread()) {
      marking_barrier_->Publish();
      WriteBarrier::ClearForThread(marking_barrier_.get());
    }
  });

  if (!is_main_thread()) {
    DCHECK_EQ(current_local_heap, this);
    current_local_heap = nullptr;
  }

  DCHECK(gc_epilogue_callbacks_.empty());
}

void LocalHeap::EnsurePersistentHandles() {
  if (!persistent_handles_) {
    persistent_handles_.reset(
        heap_->isolate()->NewPersistentHandles().release());
    persistent_handles_->Attach(this);
  }
}

void LocalHeap::AttachPersistentHandles(
    std::unique_ptr<PersistentHandles> persistent_handles) {
  DCHECK_NULL(persistent_handles_);
  persistent_handles_ = std::move(persistent_handles);
  persistent_handles_->Attach(this);
}

std::unique_ptr<PersistentHandles> LocalHeap::DetachPersistentHandles() {
  if (persistent_handles_) persistent_handles_->Detach();
  return std::move(persistent_handles_);
}

#ifdef DEBUG
bool LocalHeap::ContainsPersistentHandle(Address* location) {
  return persistent_handles_ ? persistent_handles_->Contains(location) : false;
}

bool LocalHeap::ContainsLocalHandle(Address* location) {
  return handles_ ? handles_->Contains(location) : false;
}

bool LocalHeap::IsHandleDereferenceAllowed() {
#ifdef DEBUG
  VerifyCurrent();
#endif
  return IsRunning(state_relaxed());
}
#endif

bool LocalHeap::IsParked() {
#ifdef DEBUG
  VerifyCurrent();
#endif
  return IsParked(state_relaxed());
}

void LocalHeap::ParkSlowPath(AllowLocalCollection allow_local) {
  while (true) {
    ThreadState current_state = kRunning;

    if (state_.compare_exchange_strong(current_state, kParked)) {
      fprintf(stderr, "[isolate %p] %s: %s thread %p: %s --> %s\n",
              heap_->isolate(), __FUNCTION__,
              is_main_thread() ? "main" : "background", this,
              ToName(current_state), ToName(kParked));
      return;
    }

    DCHECK(LocalHeap::IsRunning(current_state));
    DCHECK(current_state & kSafepointRequested ||
           (current_state & kCollectionRequested && is_main_thread()));

    if (is_main_thread()) {
      if (current_state & kSafepointRequested) {
        if (state_.compare_exchange_strong(current_state,
                                           ToParked(current_state))) {
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p: %s "
                  "--> %s\n",
                  heap_->isolate(), __FUNCTION__, this, ToName(current_state),
                  ToName(ToParked(current_state)));
          heap_->safepoint()->NotifyPark();
          if (current_state & kCollectionRequested)
            heap_->collection_barrier_->CancelCollectionAndResumeThreads();
          return;
        } else {
          continue;
        }
      }

      if (current_state & kCollectionRequested) {
        if (allow_local == AllowLocalCollection::kYes)
          heap_->CollectGarbageForBackground(this);

        if (state_.compare_exchange_strong(current_state,
                                           ToParked(current_state))) {
          if (allow_local == AllowLocalCollection::kNo)
            heap_->collection_barrier_->CancelCollectionAndResumeThreads();
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p: local gc forbidden, %s "
                  "--> %s\n",
                  heap_->isolate(), __FUNCTION__, this, ToName(current_state),
                  ToName(ToParked(current_state)));
          return;
        } else {
          continue;
        }
      }
    } else {
      CHECK_EQ(current_state, kRunning | kSafepointRequested);
      CHECK(state_.compare_exchange_strong(current_state,
                                           kParked | kSafepointRequested));
      fprintf(stderr,
              "[isolate %p] Invoke NotifyPark() on background thread %p"
              "(%s --> %s)\n",
              heap_->isolate(), this, ToName(current_state),
              ToName(kParked | kSafepointRequested));
      heap_->safepoint()->NotifyPark();
      return;
    }

    current_state = kRunning;
  }
}

void LocalHeap::UnparkSlowPath(AllowLocalCollection allow_local) {
  int iterations = 0;

  while (true) {
    ThreadState current_state = kParked;

    if (state_.compare_exchange_strong(current_state, kRunning)) {
      if (is_main_thread()) {
        fprintf(stderr,
                "[isolate %p] %s: main thread %p state: %s --> %s "
                "(iteration %d).\n",
                heap_->isolate(), __FUNCTION__, this, ToName(current_state),
                ToName(kRunning), iterations);
      }
      return;
    }

    if (!LocalHeap::IsParked(current_state)) {
      fprintf(stderr, "[isolate %p] %s: %s thread %p state: %x %s\n",
              heap_->isolate(), __FUNCTION__,
              is_main_thread() ? "main" : "background", this, current_state,
              ToName(current_state));
    }

    DCHECK(LocalHeap::IsParked(current_state));
    DCHECK(current_state & kSafepointRequested ||
           (current_state & kCollectionRequested && is_main_thread()));

    if (is_main_thread()) {
      if (current_state & kSafepointRequested) {
        SleepInUnpark();
      }

      if (current_state & kCollectionRequested) {
        if (!state_.compare_exchange_strong(current_state,
                                            ToRunning(current_state)))
          continue;

        if (allow_local == AllowLocalCollection::kYes) {
          heap_->CollectGarbageForBackground(this);
        }

        return;
      }
    } else {
      SleepInUnpark();
    }

    iterations++;
  }
}

void LocalHeap::SleepInUnpark() {
  GCTracer::Scope::ScopeId scope_id;
  ThreadKind thread_kind;

  if (is_main_thread()) {
    scope_id = GCTracer::Scope::UNPARK;
    thread_kind = ThreadKind::kMain;
  } else {
    scope_id = GCTracer::Scope::BACKGROUND_UNPARK;
    thread_kind = ThreadKind::kBackground;
  }

  TRACE_GC1(heap_->tracer(), GCTracer::Scope::BACKGROUND_UNPARK,
            ThreadKind::kBackground);
  heap_->safepoint()->WaitInUnpark();
}

void LocalHeap::EnsureParkedBeforeDestruction() {
  DCHECK_IMPLIES(!is_main_thread(), IsParked());
}

void LocalHeap::SafepointSlowPath() {
  if (is_main_thread()) {
    ThreadState current_state = state_relaxed();
    DCHECK(current_state & kSafepointRequested ||
           (current_state & kCollectionRequested && is_main_thread()));

    if (current_state & kCollectionRequested) {
      heap_->CollectGarbageForBackground(this);
    }

    if (current_state & kSafepointRequested) {
      SleepInSafepoint();
    }
  } else {
    SleepInSafepoint();
  }
}

void LocalHeap::SleepInSafepoint() {
  GCTracer::Scope::ScopeId scope_id;
  ThreadKind thread_kind;

  if (is_main_thread()) {
    scope_id = GCTracer::Scope::SAFEPOINT;
    thread_kind = ThreadKind::kMain;
  } else {
    scope_id = GCTracer::Scope::BACKGROUND_SAFEPOINT;
    thread_kind = ThreadKind::kBackground;
  }

  TRACE_GC1(heap_->tracer(), scope_id, thread_kind);

  // Parking the running thread here is an optimization. It means we do not need
  // to wake up this thread before the next safepoint.
  ThreadState old_state = state_.fetch_or(kParked);
  CHECK(IsRunning(old_state));
  CHECK(old_state & kSafepointRequested);
  CHECK_IMPLIES(old_state & kCollectionRequested, is_main_thread());

  heap_->safepoint()->WaitInSafepoint();

  Unpark(AllowLocalCollection::kYes);
}

void LocalHeap::FreeLinearAllocationArea() {
  old_space_allocator_.FreeLinearAllocationArea();
}

void LocalHeap::MakeLinearAllocationAreaIterable() {
  old_space_allocator_.MakeLinearAllocationAreaIterable();
}

void LocalHeap::MarkLinearAllocationAreaBlack() {
  old_space_allocator_.MarkLinearAllocationAreaBlack();
}

void LocalHeap::UnmarkLinearAllocationArea() {
  old_space_allocator_.UnmarkLinearAllocationArea();
}

bool LocalHeap::TryPerformCollection() {
  if (is_main_thread()) {
    heap_->CollectGarbageForBackground(this);
    return true;
  } else {
    if (shutdown_requested_) {
      return false;
    }

    bool request_succeeded = heap_->collection_barrier_->RequestGC();

    if (!request_succeeded) {
      // Isolate is about to shut down, the main thread won't perform a GC
      // anymore.
      CHECK(!shutdown_requested_);
      shutdown_requested_ = true;
      return false;
    }

    LocalHeap* main_thread = heap_->main_thread_local_heap();

    ThreadState old_state = main_thread->state_.fetch_or(kCollectionRequested);
    fprintf(stderr,
            "[isolate %p] %s: main thread %p state: add kCollectionRequested "
            "(old_state %s).\n",
            heap_->isolate(), __FUNCTION__, main_thread, ToName(old_state));

    if (IsRunning(old_state)) {
      bool performed_gc =
          heap_->collection_barrier_->AwaitCollectionBackground(this);
      return performed_gc;
    } else {
      DCHECK(IsParked(old_state));
      return false;
    }
  }
}

Address LocalHeap::PerformCollectionAndAllocateAgain(
    int object_size, AllocationType type, AllocationOrigin origin,
    AllocationAlignment alignment) {
  CHECK(!allocation_failed_);
  CHECK(!main_thread_parked_);
  allocation_failed_ = true;
  static const int kMaxNumberOfRetries = 3;

  for (int i = 0; i < kMaxNumberOfRetries; i++) {
    if (!TryPerformCollection()) {
      main_thread_parked_ = true;
    }

    AllocationResult result = AllocateRaw(object_size, type, origin, alignment);

    if (!result.IsRetry()) {
      allocation_failed_ = false;
      main_thread_parked_ = false;
      return result.ToObjectChecked().address();
    }
  }

  heap_->FatalProcessOutOfMemory("LocalHeap: allocation failed");
}

void LocalHeap::AddGCEpilogueCallback(GCEpilogueCallback* callback,
                                      void* data) {
  DCHECK(!IsParked());
  std::pair<GCEpilogueCallback*, void*> callback_and_data(callback, data);
  DCHECK_EQ(std::find(gc_epilogue_callbacks_.begin(),
                      gc_epilogue_callbacks_.end(), callback_and_data),
            gc_epilogue_callbacks_.end());
  gc_epilogue_callbacks_.push_back(callback_and_data);
}

void LocalHeap::RemoveGCEpilogueCallback(GCEpilogueCallback* callback,
                                         void* data) {
  DCHECK(!IsParked());
  std::pair<GCEpilogueCallback*, void*> callback_and_data(callback, data);
  auto it = std::find(gc_epilogue_callbacks_.begin(),
                      gc_epilogue_callbacks_.end(), callback_and_data);
  *it = gc_epilogue_callbacks_.back();
  gc_epilogue_callbacks_.pop_back();
}

void LocalHeap::InvokeGCEpilogueCallbacksInSafepoint() {
  for (auto callback_and_data : gc_epilogue_callbacks_) {
    callback_and_data.first(callback_and_data.second);
  }
}

}  // namespace internal
}  // namespace v8
