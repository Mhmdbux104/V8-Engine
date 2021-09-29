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
  ThreadState state = state_relaxed();
  return state == kRunning || state == kSafepointRequested;
}
#endif

bool LocalHeap::IsParked() {
#ifdef DEBUG
  VerifyCurrent();
#endif
  ThreadState state = state_relaxed();
  return state == kParked || state == kParkedSafepointRequested;
}

void LocalHeap::ParkSlowPath(AllowLocalCollection allow_local) {
  while (true) {
    ThreadState current_state = kRunning;

    if (state_.compare_exchange_strong(current_state, kParked)) {
      fprintf(stderr, "[isolate %p] %s: %s thread %p: kRunning --> kParked\n",
              heap_->isolate(), __FUNCTION__,
              is_main_thread() ? "main" : "background", this);
      return;
    }

    CHECK_EQ(current_state, kSafepointRequested);

    if (is_main_thread()) {
      if (heap()->IsSharedGCRequested()) {
        CHECK_EQ(current_state, kSafepointRequested);
        CHECK(state_.compare_exchange_strong(current_state,
                                             kParkedSafepointRequested));
        fprintf(stderr,
                "[isolate %p] %s: Invoke NotifyPark() on main thread %p"
                "(kSafepointRequested --> kParkedSafepointRequested)\n",
                heap_->isolate(), __FUNCTION__, this);
        heap_->safepoint()->NotifyPark();
        return;
      } else if (heap()->CollectionRequested()) {
        if (allow_local == AllowLocalCollection::kYes) {
          fprintf(stderr, "[isolate %p] %s: main thread %p performs GC.\n",
                  heap_->isolate(), __FUNCTION__, this);
          heap_->CollectGarbageForBackground(this);
        } else {
          CHECK_EQ(current_state, kSafepointRequested);
          CHECK(state_.compare_exchange_strong(current_state, kParked));
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p state (kSafepointRequested "
                  "--> kParked) - GC wasn't allowed at this point\n",
                  heap_->isolate(), __FUNCTION__, this);
          return;
        }
      } else {
        UNREACHABLE();
      }
    } else {
      CHECK_EQ(current_state, kSafepointRequested);
      CHECK(state_.compare_exchange_strong(current_state,
                                           kParkedSafepointRequested));
      fprintf(stderr,
              "[isolate %p] Invoke NotifyPark() on background thread %p"
              "(kSafepointRequested --> kParkedSafepointRequested)\n",
              heap_->isolate(), this);
      heap_->safepoint()->NotifyPark();
      return;
    }

    current_state = kRunning;
  }
}

void LocalHeap::UnparkSlowPath(AllowLocalCollection allow_local) {
  int iterations = 0;

  while (true) {
    ThreadState expected = kParked;

    if (state_.compare_exchange_strong(expected, kRunning)) {
      if (is_main_thread()) {
        fprintf(stderr,
                "[isolate %p] %s: main thread %p state: kParked --> kRunning "
                "(iteration %d).\n",
                heap_->isolate(), __FUNCTION__, this, iterations);
      }
      return;
    }

    CHECK_EQ(expected, kParkedSafepointRequested);

    if (is_main_thread()) {
      bool shared_gc_requested = false;

      CHECK_EQ(expected, kParkedSafepointRequested);
      fprintf(stderr,
              "[isolate %p] %s: main thread state %p was "
              "kParkedSafepointRequested (iterations=%d).\n",
              heap_->isolate(), __FUNCTION__, this, iterations);

      if (heap()->IsSharedGCRequested()) {
        fprintf(stderr,
                "[isolate %p] %s: main thread %p sleeps in unpark until shared "
                "GC is finished  (iterations %d).\n",
                heap_->isolate(), __FUNCTION__, this, iterations);
        SleepInUnpark();
        fprintf(stderr,
                "[isolate %p] %s: main thread %p resumes after shared GC "
                "(iterations %d).\n",
                heap_->isolate(), __FUNCTION__, this, iterations);
        shared_gc_requested = true;
      } else {
        fprintf(stderr,
                "[isolate %p] %s: main thread %p but no shared GC requested "
                "(iterations=%d).\n",
                heap_->isolate(), __FUNCTION__, this, iterations);
      }

      if (heap()->CollectionRequested()) {
        ThreadState expected = kParkedSafepointRequested;
        if (!state_.compare_exchange_strong(expected, kRunning)) {
          fprintf(stderr,
                  "[isolate %p] %s: CAS kParkedSafepointRequested -> kRunning "
                  "failed on CollectionRequested(): state was %d, ran shared "
                  "gc = %s\n",
                  heap_->isolate(), __FUNCTION__, expected,
                  shared_gc_requested ? "true" : "false");
          CHECK(false);
        }

        if (allow_local == AllowLocalCollection::kYes) {
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p performs local GC "
                  "(iterations %d).\n",
                  heap_->isolate(), __FUNCTION__, this, iterations);
          heap_->CollectGarbageForBackground(this);
        } else {
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p can't perform local GC "
                  "because it is forbidden atm (iterations %d).\n",
                  heap_->isolate(), __FUNCTION__, this, iterations);
        }

        return;
      } else {
        fprintf(stderr,
                "[isolate %p] %s: main thread %p but no local GC requested "
                "(iterations=%d).\n",
                heap_->isolate(), __FUNCTION__, this, iterations);
      }

      // We can't guarantee that either local or shared GC was initiated. A
      // parked thread continues running during a GC. So it might observe the
      // state kParkedSafepointRequested and then get de-scheduled. When it
      // later continues the GC might already be finished and flags all cleared.

      // if (!run) {
      //   fprintf(stderr,
      //           "[isolate %p] %s: Neither shared nor local GC on main "
      //           "thread %p slow path (iterations=%d, local_heap=%p) read
      //           state " "again (%d, %d, %d).\n", heap_->isolate(),
      //           __FUNCTION__, this, iterations, this, state_relaxed(),
      //           state_relaxed(), state_relaxed());
      //   CHECK_WITH_MSG(false, "Neither shared nor local GC was requested.");
      // }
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
    CHECK_EQ(kSafepointRequested, state_relaxed());
    bool run = false;

    if (heap()->CollectionRequested()) {
      fprintf(stderr, "[isolate %p] %s: main thread %p performs local GC.\n",
              heap_->isolate(), __FUNCTION__, this);
      heap_->CollectGarbageForBackground(this);
      run = true;
    }

    if (heap()->IsSharedGCRequested()) {
      fprintf(stderr,
              "[isolate %p] %s: main thread %p stops in SleepInSafepoint() for "
              "shared GC.\n",
              heap_->isolate(), __FUNCTION__, this);
      SleepInSafepoint();
      run = true;
    }

    CHECK(run);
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

  if (is_main_thread()) {
    heap_->safepoint()->WaitUntilArmed(this);
  }

  ThreadState old_state = state_.exchange(kSafepoint);
  CHECK((is_main_thread() && old_state == kRunning) ||
        old_state == kSafepointRequested);

  heap_->safepoint()->WaitInSafepoint();
  // This might be a bit surprising, IsolateSafepoint transitions the state
  // from Safepoint (--> Running) --> Parked when returning from the
  // safepoint.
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
    ThreadState current = main_thread->state_relaxed();

    while (true) {
      switch (current) {
        case kRunning: {
          if (main_thread->state_.compare_exchange_strong(
                  current, kSafepointRequested)) {
            fprintf(
                stderr,
                "[isolate %p] %s: main thread %p switched from kRunning --> "
                "kSafepointRequested\n",
                heap_->isolate(), __FUNCTION__, main_thread);
            bool performed_gc =
                heap_->collection_barrier_->AwaitCollectionBackground(this);
            return performed_gc;
          }
          break;
        }

        case kSafepointRequested: {
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p is already "
                  "kSafepointRequested, wait for local GC (local_heap %p)\n",
                  heap_->isolate(), __FUNCTION__, main_thread, this);
          bool performed_gc =
              heap_->collection_barrier_->AwaitCollectionBackground(this);
          return performed_gc;
        }

        case kParked:
          if (main_thread->state_.compare_exchange_strong(
                  current, kParkedSafepointRequested)) {
            fprintf(stderr,
                    "[isolate %p] %s: main thread %p switched from kParked --> "
                    "kParkedSafepointRequested, CONTINUE local_heap %p\n",
                    heap_->isolate(), __FUNCTION__, main_thread, this);
            return false;
          }
          break;

        case kParkedSafepointRequested:
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p is already "
                  "kParkedSafepointRequested, CONTINUE (local_heap %p)\n",
                  heap_->isolate(), __FUNCTION__, main_thread, this);
          return false;

        case kSafepoint:
          // Main thread entered safepoint for shared GC. We cannot do a regular
          // GC now.
          fprintf(stderr,
                  "[isolate %p] %s: main thread %p is already kSafepoint, "
                  "CONTINUE (local_heap %p)\n",
                  heap_->isolate(), __FUNCTION__, main_thread, this);
          return false;
      }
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
