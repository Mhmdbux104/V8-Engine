// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/incremental-marking-job.h"

#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/execution/isolate.h"
#include "src/execution/vm-state-inl.h"
#include "src/flags/flags.h"
#include "src/heap/base/incremental-marking-schedule.h"
#include "src/heap/cppgc-js/cpp-heap.h"
#include "src/heap/cppgc/marker.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/incremental-marking.h"
#include "src/init/v8.h"
#include "src/tasks/cancelable-task.h"

namespace v8::internal {

class IncrementalMarkingJob::Task final : public CancelableTask {
 public:
  Task(Isolate* isolate, IncrementalMarkingJob* job, StackState stack_state)
      : CancelableTask(isolate),
        isolate_(isolate),
        job_(job),
        stack_state_(stack_state) {}

  // CancelableTask overrides.
  void RunInternal() override;

  Isolate* isolate() const { return isolate_; }

 private:
  Isolate* const isolate_;
  IncrementalMarkingJob* const job_;
  const StackState stack_state_;
};

IncrementalMarkingJob::IncrementalMarkingJob(Heap* heap)
    : heap_(heap),
      foreground_task_runner_(V8::GetCurrentPlatform()->GetForegroundTaskRunner(
          reinterpret_cast<v8::Isolate*>(heap->isolate()))) {
  CHECK(v8_flags.incremental_marking_task);
}

namespace {

constexpr size_t kNumOfBailoutObjectsForNormalTask = 512;

}  // namespace

void IncrementalMarkingJob::ScheduleTask(TaskType task_type) {
  base::MutexGuard guard(&mutex_);

  if (pending_task_.has_value() || heap_->IsTearingDown()) {
    return;
  }

  const bool non_nestable_tasks_enabled =
      foreground_task_runner_->NonNestableTasksEnabled();
  auto task = std::make_unique<Task>(heap_->isolate(), this,
                                     non_nestable_tasks_enabled
                                         ? StackState::kNoHeapPointers
                                         : StackState::kMayContainHeapPointers);
  if (non_nestable_tasks_enabled) {
    if (task_type == TaskType::kNormal) {
      foreground_task_runner_->PostNonNestableTask(std::move(task));
    } else {
      foreground_task_runner_->PostNonNestableDelayedTask(
          std::move(task), v8_flags.incremental_marking_task_delay_ms);
    }
  } else {
    if (task_type == TaskType::kNormal) {
      foreground_task_runner_->PostTask(std::move(task));
    } else {
      foreground_task_runner_->PostDelayedTask(
          std::move(task), v8_flags.incremental_marking_task_delay_ms);
    }
  }

  pending_task_.emplace(task_type);
  scheduled_time_ = v8::base::TimeTicks::Now();
  if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
    heap_->isolate()->PrintWithTimestamp(
        "[IncrementalMarking] Schedule task type: %s\n",
        task_type == TaskType::kNormal ? "normal" : "delayed");
  }
}

void IncrementalMarkingJob::Task::RunInternal() {
  VMState<GC> state(isolate());
  TRACE_EVENT_CALL_STATS_SCOPED(isolate(), "v8", "V8.Task");

  Heap* heap = isolate()->heap();

  {
    base::MutexGuard guard(&job_->mutex_);
    heap->tracer()->RecordTimeToIncrementalMarkingTask(
        (v8::base::TimeTicks::Now() - job_->scheduled_time_).InMillisecondsF());
    job_->scheduled_time_ = v8::base::TimeTicks();
  }

  EmbedderStackStateScope scope(
      heap, EmbedderStackStateScope::kImplicitThroughTask, stack_state_);

  IncrementalMarking* incremental_marking = heap->incremental_marking();
  if (incremental_marking->IsStopped()) {
    if (heap->IncrementalMarkingLimitReached() !=
        Heap::IncrementalMarkingLimit::kNoLimit) {
      heap->StartIncrementalMarking(heap->GCFlagsForIncrementalMarking(),
                                    GarbageCollectionReason::kTask,
                                    kGCCallbackScheduleIdleGarbageCollection);
    }
  }

  // Clear this flag after StartIncrementalMarking() call to avoid scheduling a
  // new task when starting incremental marking from a task.
  {
    base::MutexGuard guard(&job_->mutex_);
    job_->pending_task_.reset();
  }

  if (incremental_marking->IsMajorMarking()) {
    heap->incremental_marking()->AdvanceAndFinalizeIfComplete();
    if (incremental_marking->IsMajorMarking()) {
      const ::heap::base::IncrementalMarkingSchedule* v8_schedule =
          incremental_marking->schedule_.get();
      const auto* cpp_heap = CppHeap::From(heap->cpp_heap());

      TaskType task_type;
      if (v8_flags.incremental_marking_task_delay_ms > 0) {
        // Default task type is pending. Below is a list of conditions that
        // require normal tasks.
        task_type = TaskType::kPending;
        if (v8_schedule->GetCurrentStepInfo().scheduled_delta_bytes() < 0) {
          task_type = TaskType::kNormal;
        }
        if (cpp_heap) {
          const cppgc::internal::MarkerBase* cpp_marker = cpp_heap->marker();
          const ::heap::base::IncrementalMarkingSchedule* cpp_schedule =
              &cpp_marker->schedule();
          if (cpp_schedule->GetCurrentStepInfo().scheduled_delta_bytes() < 0) {
            task_type = TaskType::kNormal;
          }
          if (cpp_marker->NumConcurrentBailoutObjects() >
              kNumOfBailoutObjectsForNormalTask) {
            task_type = TaskType::kNormal;
            if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
              isolate()->PrintWithTimestamp(
                  "[IncrementalMarking] Switching task type to normal due to "
                  "CppHeap bailout objects (%zu objects; threshold: %zu)\n",
                  cpp_marker->NumConcurrentBailoutObjects(),
                  kNumOfBailoutObjectsForNormalTask);
            }
          }
        }
      } else {
        task_type = TaskType::kNormal;
        if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
          isolate()->PrintWithTimestamp(
              "[IncrementalMarking] Using regular task based on flags");
        }
      }
      job_->ScheduleTask(task_type);
    }
  }
}

v8::base::TimeDelta IncrementalMarkingJob::CurrentTimeToTask() const {
  if (scheduled_time_.IsNull()) return v8::base::TimeDelta();

  return v8::base::TimeTicks::Now() - scheduled_time_;
}

}  // namespace v8::internal
