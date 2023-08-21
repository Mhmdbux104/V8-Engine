// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/incremental-marking-job.h"

#include "include/v8-platform.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/execution/isolate.h"
#include "src/execution/vm-state-inl.h"
#include "src/flags/flags.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/incremental-marking.h"
#include "src/init/v8.h"
#include "src/tasks/cancelable-task.h"

namespace v8::internal {

class IncrementalMarkingJob::Task : public CancelableTask {
 public:
  Task(Isolate* isolate, IncrementalMarkingJob* job, StackState stack_state)
      : CancelableTask(isolate),
        isolate_(isolate),
        job_(job),
        stack_state_(stack_state) {}

  // CancelableTask overrides.
  void RunInternal() override;

 protected:
  Isolate* const isolate_;
  IncrementalMarkingJob* const job_;
  const StackState stack_state_;
};

class IncrementalMarkingJob::LowPriorityFinalizationTask final
    : public IncrementalMarkingJob::Task {
 public:
  LowPriorityFinalizationTask(Isolate* isolate, IncrementalMarkingJob* job,
                              StackState stack_state)
      : IncrementalMarkingJob::Task(isolate, job, stack_state) {}

  // CancelableTask overrides.
  void RunInternal() override;
};

IncrementalMarkingJob::IncrementalMarkingJob(Heap* heap)
    : heap_(heap),
      foreground_task_runner_(heap->GetForegroundTaskRunner()),
      low_priority_foreground_task_runner_(
          V8::GetCurrentPlatform()->GetForegroundTaskRunner(
              reinterpret_cast<v8::Isolate*>(heap_->isolate()),
              v8::TaskPriority::kBestEffort)) {
  CHECK(v8_flags.incremental_marking_task);
}

void IncrementalMarkingJob::ScheduleLowPriorityFinalizationTask(
    base::TimeDelta max_delay) {
  {
    base::MutexGuard guard(&mutex_);

    if (pending_low_priority_finalization_task_ || heap_->IsTearingDown()) {
      return;
    }

    if (pending_task_.has_value()) {
      TryAbortResult abort_result =
          heap_->isolate()->cancelable_task_manager()->TryAbort(
              pending_task_id_);
      // We will never see already removed tasks here as they would have had
      // their `pending_task_` and `pending_task_id_` set differently.
      CHECK_EQ(abort_result, TryAbortResult::kTaskAborted);
      pending_task_id_ = CancelableTaskManager::kInvalidTaskId;
      scheduled_time_ = v8::base::TimeTicks();
      pending_task_.reset();
    }

    const bool non_nestable_tasks_enabled =
        low_priority_foreground_task_runner_->NonNestableTasksEnabled();
    auto task = std::make_unique<LowPriorityFinalizationTask>(
        heap_->isolate(), this,
        non_nestable_tasks_enabled ? StackState::kNoHeapPointers
                                   : StackState::kMayContainHeapPointers);
    if (non_nestable_tasks_enabled) {
      low_priority_foreground_task_runner_->PostNonNestableTask(
          std::move(task));
    } else {
      low_priority_foreground_task_runner_->PostTask(std::move(task));
    }

    pending_low_priority_finalization_task_ = true;
    if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
      heap_->isolate()->PrintWithTimestamp(
          "[IncrementalMarking] Job: Schedule (low priority finalization)\n");
    }
  }
  // ScheduleTask(TaskType::kPending, max_delay);
}

void IncrementalMarkingJob::ScheduleTask(TaskType task_type,
                                         base::TimeDelta delay) {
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
  pending_task_.emplace(task_type);
  scheduled_time_ = v8::base::TimeTicks::Now();
  pending_task_id_ = task->id();

  if (non_nestable_tasks_enabled) {
    if (task_type == TaskType::kNormal) {
      foreground_task_runner_->PostNonNestableTask(std::move(task));
    } else {
      foreground_task_runner_->PostNonNestableDelayedTask(std::move(task),
                                                          delay.InSecondsF());
    }
  } else {
    if (task_type == TaskType::kNormal) {
      foreground_task_runner_->PostTask(std::move(task));
    } else {
      foreground_task_runner_->PostDelayedTask(std::move(task),
                                               delay.InSecondsF());
    }
  }

  if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
    heap_->isolate()->PrintWithTimestamp(
        "[IncrementalMarking] Job: Schedule (%s)\n", ToString(task_type));
  }
}

void IncrementalMarkingJob::LowPriorityFinalizationTask::RunInternal() {
  VMState<GC> state(isolate_);
  TRACE_EVENT_CALL_STATS_SCOPED(isolate_, "v8", "V8.Task");

  Heap* heap = isolate_->heap();
  EmbedderStackStateScope scope(
      heap, EmbedderStackStateScope::kImplicitThroughTask, stack_state_);

  // Clear this flag after StartIncrementalMarking() call to avoid scheduling a
  // new task when starting incremental marking from a task.
  {
    base::MutexGuard guard(&job_->mutex_);
    if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
      job_->heap_->isolate()->PrintWithTimestamp(
          "[IncrementalMarking] Job: Run (low priority finalization)\n");
    }
    job_->pending_low_priority_finalization_task_ = false;
  }

  IncrementalMarking* incremental_marking = heap->incremental_marking();
  if (incremental_marking->IsMajorMarking()) {
    incremental_marking->AdvanceAndFinalizeIfComplete();
  }
}

void IncrementalMarkingJob::Task::RunInternal() {
  VMState<GC> state(isolate_);
  TRACE_EVENT_CALL_STATS_SCOPED(isolate_, "v8", "V8.Task");

  isolate_->stack_guard()->ClearStartIncrementalMarking();

  Heap* heap = isolate_->heap();

  {
    base::MutexGuard guard(&job_->mutex_);
    heap->tracer()->RecordTimeToIncrementalMarkingTask(
        v8::base::TimeTicks::Now() - job_->scheduled_time_);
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
    } else if (v8_flags.minor_ms && v8_flags.concurrent_minor_ms_marking) {
      heap->StartMinorMSIncrementalMarkingIfNeeded();
    }
  }

  // Clear this flag after StartIncrementalMarking() call to avoid scheduling a
  // new task when starting incremental marking from a task.
  {
    base::MutexGuard guard(&job_->mutex_);
    if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
      job_->heap_->isolate()->PrintWithTimestamp(
          "[IncrementalMarking] Job: Run (%s)\n",
          ToString(job_->pending_task_.value()));
    }
    job_->pending_task_.reset();
    job_->pending_task_id_ = CancelableTaskManager::kInvalidTaskId;
  }

  if (incremental_marking->IsMajorMarking()) {
    incremental_marking->AdvanceAndFinalizeIfComplete();
    if (incremental_marking->IsMajorMarking()) {
      TaskType task_type;
      if (v8_flags.incremental_marking_task_delay_ms > 0) {
        task_type = incremental_marking->IsAheadOfSchedule()
                        ? TaskType::kPending
                        : TaskType::kNormal;
      } else {
        task_type = TaskType::kNormal;
        if (V8_UNLIKELY(v8_flags.trace_incremental_marking)) {
          isolate_->PrintWithTimestamp(
              "[IncrementalMarking] Using regular task based on flags\n");
        }
      }
      job_->ScheduleTask(task_type);
    }
  }
}

base::Optional<base::TimeDelta> IncrementalMarkingJob::CurrentTimeToTask()
    const {
  base::Optional<base::TimeDelta> current_time_to_task;
  if (pending_task_.has_value()) {
    const auto now = base::TimeTicks::Now();
    if (pending_task_.value() == TaskType::kNormal) {
      DCHECK_GE(now, scheduled_time_);
      current_time_to_task.emplace(now - scheduled_time_);
    } else {
      const auto delta = (now - scheduled_time_) -
                         base::TimeDelta::FromMilliseconds(
                             v8_flags.incremental_marking_task_delay_ms);
      if (delta > base::TimeDelta::FromMilliseconds(0)) {
        current_time_to_task.emplace(delta);
      }
    }
  }
  return current_time_to_task;
}

base::Optional<v8::base::TimeDelta> IncrementalMarkingJob::AverageTimeToTask()
    const {
  return heap_->tracer()->AverageTimeToIncrementalMarkingTask();
}

}  // namespace v8::internal
