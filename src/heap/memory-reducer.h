// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_REDUCER_H_
#define V8_HEAP_MEMORY_REDUCER_H_

#include "include/v8-platform.h"
#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

namespace heap {
class HeapTester;
}  // namespace heap

class Heap;

// The goal of the MemoryReducer class is to detect transition of the mutator
// from high allocation phase to low allocation phase and to collect potential
// garbage created in the high allocation phase.
//
// The class implements an automaton with the following states and transitions.
//
// There are three states used: UNINIT, DISABLED and WAIT
//
// Transitions:  UNINIT ---> DISABLED <--> WAIT
//                 |                        ^
//                 |                        |
//                 +------------------------+
//
// UNINIT is the initial state and will never be entered again as soon as the
// automaton leaves this state. Otherwise it behaves the same as the DISABLED
// state. In this the memory reducer isn't considered running.
//
// In the WAIT state the MemoryReducer is considered to be running. Here it is
// either waiting for a timer event or a GC.
class V8_EXPORT_PRIVATE MemoryReducer {
 public:
  enum Id { kUninit, kDisabled, kWait };

  enum class Action {
    kNone,
    kStartTimer,
    kStartGC,
  };

  class State {
   public:
    static State CreateUninitialized() { return {kUninit, 0, 0, 0, 0}; }

    static State CreateDisabled(double last_gc_time_ms,
                                size_t committed_memory) {
      return {kDisabled, 0, 0, last_gc_time_ms, committed_memory};
    }

    static State CreateWait(int started_gcs, double next_gc_time_ms,
                            double last_gc_time_ms) {
      return {kWait, started_gcs, next_gc_time_ms, last_gc_time_ms, 0};
    }

    Id id() const { return id_; }

    int performed_gcs() const {
      DCHECK(id() == kWait);
      return performed_gcs_;
    }

    double next_gc_start_ms() const {
      DCHECK_EQ(id(), kWait);
      return next_gc_start_ms_;
    }

    double last_gc_time_ms() const {
      DCHECK(id() == kUninit || id() == kDisabled || id() == kWait);
      return last_gc_time_ms_;
    }

    size_t committed_memory_at_last_run() const {
      DCHECK(id() == kUninit || id() == kDisabled);
      return committed_memory_at_last_run_;
    }

    bool operator==(State const& rhs) const {
      return id_ == rhs.id_ && performed_gcs_ == rhs.performed_gcs_ &&
             next_gc_start_ms_ == rhs.next_gc_start_ms_ &&
             last_gc_time_ms_ == rhs.last_gc_time_ms_ &&
             committed_memory_at_last_run_ == rhs.committed_memory_at_last_run_;
    }

   private:
    State(Id action, int started_gcs, double next_gc_start_ms,
          double last_gc_time_ms, size_t committed_memory_at_last_run)
        : id_(action),
          performed_gcs_(started_gcs),
          next_gc_start_ms_(next_gc_start_ms),
          last_gc_time_ms_(last_gc_time_ms),
          committed_memory_at_last_run_(committed_memory_at_last_run) {}

    // The current state.
    Id id_;

    // The number of GCs that were already started since the MemoryReducer got
    // activated again.
    int performed_gcs_;

    // By this time in the future the next GC will be potentially scheduled.
    double next_gc_start_ms_;

    // The time of the last GC performed.
    double last_gc_time_ms_;

    // The committed memory after the last GC.
    size_t committed_memory_at_last_run_;
  };

  enum EventType { kTimer, kMarkCompact, kPossibleGarbage };

  struct Event {
    EventType type;
    double time_ms;
    size_t committed_memory;
    bool next_gc_likely_to_collect_more;
    bool should_start_incremental_gc;
    bool can_start_incremental_gc;
  };

  explicit MemoryReducer(Heap* heap);
  MemoryReducer(const MemoryReducer&) = delete;
  MemoryReducer& operator=(const MemoryReducer&) = delete;
  // Callbacks.
  void NotifyMarkCompact(size_t committed_memory_before);
  void NotifyPossibleGarbage();
  // The step function that computes the next state from the current state and
  // the incoming event.
  static std::pair<State, Action> Step(const State& state, const Event& event);
  // Posts a timer task that will call NotifyTimer after the given delay.
  void ScheduleTimer(double delay_ms);
  void TearDown();
  static const int kLongDelayMs;
  static const int kShortDelayMs;
  static const int kWatchdogDelayMs;
  static const int kMaxNumberOfGCs;
  // The committed memory has to increase by at least this factor since the
  // last run in order to trigger a new run after mark-compact.
  static const double kCommittedMemoryFactor;
  // The committed memory has to increase by at least this amount since the
  // last run in order to trigger a new run after mark-compact.
  static const size_t kCommittedMemoryDelta;

  Heap* heap() { return heap_; }

  bool ShouldGrowHeapSlowly() { return state_.id() == kDisabled; }

  static int MaxNumberOfGCs();

 private:
  class TimerTask : public v8::internal::CancelableTask {
   public:
    explicit TimerTask(MemoryReducer* memory_reducer);
    TimerTask(const TimerTask&) = delete;
    TimerTask& operator=(const TimerTask&) = delete;

   private:
    // v8::internal::CancelableTask overrides.
    void RunInternal() override;
    MemoryReducer* memory_reducer_;
  };

  void NotifyTimer(const Event& event);

  static bool WatchdogGC(const State& state, const Event& event);

  Heap* heap_;
  std::shared_ptr<v8::TaskRunner> taskrunner_;
  State state_;
  unsigned int js_calls_counter_;
  double js_calls_sample_time_ms_;
  int start_delay_ms_ = false;

  // Used in cctest.
  friend class heap::HeapTester;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MEMORY_REDUCER_H_
