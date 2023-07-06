// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/memory-reducer.h"

#include "src/flags/flags.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/incremental-marking.h"
#include "src/init/v8.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

const int MemoryReducer::kLongDelayMs = 8000;
const int MemoryReducer::kShortDelayMs = 500;
const int MemoryReducer::kWatchdogDelayMs = 100000;
const int MemoryReducer::kMaxNumberOfGCs = 3;
const double MemoryReducer::kCommittedMemoryFactor = 1.1;
const size_t MemoryReducer::kCommittedMemoryDelta = 10 * MB;

MemoryReducer::MemoryReducer(Heap* heap)
    : heap_(heap),
      taskrunner_(V8::GetCurrentPlatform()->GetForegroundTaskRunner(
          reinterpret_cast<v8::Isolate*>(heap->isolate()))),
      state_(State::CreateUninitialized()),
      js_calls_counter_(0),
      js_calls_sample_time_ms_(0.0) {
  DCHECK(v8_flags.incremental_marking);
  DCHECK(v8_flags.memory_reducer);
}

MemoryReducer::TimerTask::TimerTask(MemoryReducer* memory_reducer)
    : CancelableTask(memory_reducer->heap()->isolate()),
      memory_reducer_(memory_reducer) {}


void MemoryReducer::TimerTask::RunInternal() {
  Heap* heap = memory_reducer_->heap();
  const double time_ms = heap->MonotonicallyIncreasingTimeInMs();
  heap->tracer()->SampleAllocation(time_ms, heap->NewSpaceAllocationCounter(),
                                   heap->OldGenerationAllocationCounter(),
                                   heap->EmbedderAllocationCounter());
  const bool low_allocation_rate = heap->HasLowAllocationRate();
  const bool optimize_for_memory = heap->ShouldOptimizeForMemoryUsage();
  if (v8_flags.trace_gc) {
    heap->isolate()->PrintWithTimestamp(
        "Memory reducer: %s, %s\n",
        low_allocation_rate ? "low alloc" : "high alloc",
        optimize_for_memory ? "background" : "foreground");
  }
  // The memory reducer will start incremental marking if
  // 1) mutator is likely idle: js call rate is low and allocation rate is low.
  // 2) mutator is in background: optimize for memory flag is set.
  const Event event{
      kTimer,
      time_ms,
      heap->CommittedOldGenerationMemory(),
      false,
      low_allocation_rate || optimize_for_memory,
      heap->incremental_marking()->IsStopped() &&
          (heap->incremental_marking()->CanBeStarted() || optimize_for_memory),
  };
  memory_reducer_->NotifyTimer(event);
}


void MemoryReducer::NotifyTimer(const Event& event) {
  DCHECK_EQ(kTimer, event.type);
  auto [new_state, action] = Step(state_, event);
  state_ = new_state;
  if (action == Action::kStartGC) {
    DCHECK(heap()->incremental_marking()->IsStopped());
    DCHECK(v8_flags.incremental_marking);
    if (v8_flags.trace_gc) {
      heap()->isolate()->PrintWithTimestamp("Memory reducer: started GC #%d\n",
                                            state_.performed_gcs() + 1);
    }
    heap()->StartIncrementalMarking(GCFlag::kReduceMemoryFootprint,
                                    GarbageCollectionReason::kMemoryReducer,
                                    kGCCallbackFlagCollectAllExternalMemory);
  } else if (action == Action::kStartTimer) {
    if (!heap()->incremental_marking()->IsStopped() &&
        heap()->ShouldOptimizeForMemoryUsage()) {
      // Make progress with pending incremental marking if memory usage has
      // higher priority than latency. This is important for background tabs
      // that do not send idle notifications.
      heap()->incremental_marking()->AdvanceAndFinalizeIfComplete();
    }
    // Re-schedule the timer.
    ScheduleTimer(state_.next_gc_start_ms() - event.time_ms);
    if (v8_flags.trace_gc) {
      heap()->isolate()->PrintWithTimestamp(
          "Memory reducer: waiting for %.f ms\n",
          state_.next_gc_start_ms() - event.time_ms);
    }
  } else {
    DCHECK_EQ(action, Action::kNone);
  }
}

void MemoryReducer::NotifyMarkCompact(size_t committed_memory_before) {
  if (!v8_flags.incremental_marking) return;
  const size_t committed_memory = heap()->CommittedOldGenerationMemory();

  // Trigger one more GC if
  // - this GC decreased committed memory,
  // - there is high fragmentation,
  const MemoryReducer::Event event{
      MemoryReducer::kMarkCompact,
      heap()->MonotonicallyIncreasingTimeInMs(),
      committed_memory,
      (committed_memory_before > committed_memory + MB) ||
          heap()->HasHighFragmentation(),
      false,
      false};
  const State old_state = state_;
  auto [new_state, action] = Step(state_, event);
  state_ = new_state;

  if (action == Action::kStartTimer) {
    // If we are transitioning to the WAIT state, start the timer.
    ScheduleTimer(state_.next_gc_start_ms() - event.time_ms);
  } else {
    DCHECK_EQ(action, Action::kNone);
  }

  if (old_state.id() == kWait &&
      (state_.id() == kDisabled ||
       old_state.performed_gcs() < state_.performed_gcs())) {
    if (v8_flags.trace_gc) {
      heap()->isolate()->PrintWithTimestamp(
          "Memory reducer: finished GC #%d (%s)\n", state_.performed_gcs(),
          state_.id() == kWait ? "will do more" : "done");
    }
  }
}

void MemoryReducer::NotifyPossibleGarbage() {
  const MemoryReducer::Event event{MemoryReducer::kPossibleGarbage,
                                   heap()->MonotonicallyIncreasingTimeInMs(),
                                   0,
                                   false,
                                   false,
                                   false};
  auto [new_state, action] = Step(state_, event);
  state_ = new_state;
  if (action == Action::kStartTimer) {
    // If we are transitioning to the WAIT state, start the timer.
    ScheduleTimer(state_.next_gc_start_ms() - event.time_ms);
  } else {
    DCHECK_EQ(action, Action::kNone);
  }
}

bool MemoryReducer::WatchdogGC(const State& state, const Event& event) {
  return state.last_gc_time_ms() != 0 &&
         event.time_ms > state.last_gc_time_ms() + kWatchdogDelayMs;
}

int MemoryReducer::MaxNumberOfGCs() {
  if (v8_flags.memory_reducer_single_gc) return 1;
  DCHECK_GT(v8_flags.memory_reducer_gc_count, 0);
  return v8_flags.memory_reducer_gc_count;
}

// For specification of this function see the comment for MemoryReducer class.
std::pair<MemoryReducer::State, MemoryReducer::Action> MemoryReducer::Step(
    const State& state, const Event& event) {
  DCHECK(v8_flags.memory_reducer);
  DCHECK(v8_flags.incremental_marking);

  switch (state.id()) {
    case kUninit:
    case kDisabled:
      switch (event.type) {
        case kTimer:
          return std::make_pair(state, Action::kNone);
        case kMarkCompact:
          if (event.committed_memory <
              std::max(
                  static_cast<size_t>(state.committed_memory_at_last_run() *
                                      kCommittedMemoryFactor),
                  state.committed_memory_at_last_run() +
                      kCommittedMemoryDelta)) {
            return std::make_pair(state, Action::kNone);
          } else {
            return std::make_pair(
                State::CreateWait(0, event.time_ms + kLongDelayMs,
                                  event.time_ms),
                Action::kStartTimer);
          }
        case kPossibleGarbage:
          return std::make_pair(
              State::CreateWait(
                  0, event.time_ms + v8_flags.gc_memory_reducer_start_delay_ms,
                  state.last_gc_time_ms()),
              Action::kStartTimer);
      }
    case kWait:
      DCHECK_LT(state.performed_gcs(), MaxNumberOfGCs());
      switch (event.type) {
        case kPossibleGarbage:
          return std::make_pair(state, Action::kNone);
        case kTimer:
          if (state.next_gc_start_ms() <= event.time_ms &&
              event.can_start_incremental_gc &&
              (event.should_start_incremental_gc || WatchdogGC(state, event))) {
            return std::make_pair(state, Action::kStartGC);
          } else {
            return std::make_pair(
                State::CreateWait(state.performed_gcs(),
                                  event.time_ms + kLongDelayMs,
                                  state.last_gc_time_ms()),
                Action::kStartTimer);
          }
        case kMarkCompact:
          if (state.next_gc_start_ms() <= event.time_ms) {
            if (state.performed_gcs() + 1 < MaxNumberOfGCs() &&
                (event.next_gc_likely_to_collect_more ||
                 state.performed_gcs() == 0)) {
              return std::make_pair(
                  State::CreateWait(state.performed_gcs() + 1,
                                    event.time_ms + kShortDelayMs,
                                    event.time_ms),
                  Action::kStartTimer);
            } else {
              return {
                  State::CreateDisabled(event.time_ms, event.committed_memory),
                  Action::kNone};
            }
          } else {
            return std::make_pair(
                State::CreateWait(state.performed_gcs(),
                                  event.time_ms + kLongDelayMs,
                                  state.last_gc_time_ms()),
                Action::kStartTimer);
          }
      }
  }
  UNREACHABLE();
}

void MemoryReducer::ScheduleTimer(double delay_ms) {
  DCHECK_LT(0, delay_ms);
  if (heap()->IsTearingDown()) return;
  // Leave some room for precision error in task scheduler.
  const double kSlackMs = 100;
  taskrunner_->PostDelayedTask(std::make_unique<MemoryReducer::TimerTask>(this),
                               (delay_ms + kSlackMs) / 1000.0);
}

void MemoryReducer::TearDown() { state_ = State::CreateUninitialized(); }

}  // namespace internal
}  // namespace v8
