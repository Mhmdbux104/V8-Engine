// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/incremental-marking-job.h"

#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/execution/isolate.h"
#include "src/execution/vm-state-inl.h"
#include "src/heap/gc-tracer.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/heap/incremental-marking.h"
#include "src/init/v8.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

class IncrementalMarkingJob::Task : public CancelableTask {
 public:
  Task(Isolate* isolate, IncrementalMarkingJob* job, StackState stack_state)
      : CancelableTask(isolate), job_(job), stack_state_(stack_state) {}

  // CancelableTask overrides.
  void RunInternal() override;

 private:
  IncrementalMarkingJob* const job_;
  StackState stack_state_;
};

IncrementalMarkingJob::IncrementalMarkingJob(Heap* heap) V8_NOEXCEPT
    : heap_(heap),
      foreground_task_runner_(V8::GetCurrentPlatform()->GetForegroundTaskRunner(
          reinterpret_cast<v8::Isolate*>(heap->isolate()))) {}

void IncrementalMarkingJob::ScheduleTask() {
  base::MutexGuard guard(&mutex_);

  if (pending_task_id_ != CancelableTaskManager::kInvalidTaskId ||
      heap_->IsTearingDown() || !v8_flags.incremental_marking_task) {
    return;
  }

  StackState stack_state = foreground_task_runner_->NonNestableTasksEnabled()
                               ? StackState::kNoHeapPointers
                               : StackState::kMayContainHeapPointers;

  auto task = std::make_unique<Task>(heap_->isolate(), this, stack_state);
  pending_task_id_ = task->id();

  scheduled_time_ = heap_->MonotonicallyIncreasingTimeInMs();

  if (foreground_task_runner_->NonNestableTasksEnabled()) {
    foreground_task_runner_->PostNonNestableTask(std::move(task));
  } else {
    foreground_task_runner_->PostTask(std::move(task));
  }
}

void IncrementalMarkingJob::RunIncrementalMarkingJob(StackState stack_state) {
  Isolate* isolate = heap_->isolate();
  VMState<GC> state(isolate);
  TRACE_EVENT_CALL_STATS_SCOPED(isolate, "v8", "V8.Task");

  isolate->stack_guard()->ClearStartIncrementalMarking();

  Heap* heap = isolate->heap();
  EmbedderStackStateScope scope(
      heap, EmbedderStackStateScope::kImplicitThroughTask, stack_state);

  heap->tracer()->RecordTimeToIncrementalMarkingTask(
      heap->MonotonicallyIncreasingTimeInMs() - scheduled_time_);
  scheduled_time_ = 0.0;

  IncrementalMarking* incremental_marking = heap->incremental_marking();
  if (incremental_marking->IsStopped()) {
    if (heap->IncrementalMarkingLimitReached() !=
        Heap::IncrementalMarkingLimit::kNoLimit) {
      heap->StartIncrementalMarking(heap->GCFlagsForIncrementalMarking(),
                                    GarbageCollectionReason::kTask,
                                    kGCCallbackScheduleIdleGarbageCollection);
    }
  }

  // Clear this flag after StartIncrementalMarking call to avoid
  // scheduling a new task when starting incremental marking.
  {
    base::MutexGuard guard(&mutex_);
    pending_task_id_ = CancelableTaskManager::kInvalidTaskId;
  }

  if (incremental_marking->IsMajorMarking()) {
    heap->incremental_marking()->AdvanceAndFinalizeIfComplete();
    if (incremental_marking->IsMajorMarking()) {
      // TODO(v8:12775): It is quite suprising that we schedule the task
      // immediately here. This was introduced since delayed task were
      // unreliable at some point. Investigate whether this is still the case
      // and whether this could be improved.
      ScheduleTask();
    }
  }
}

void IncrementalMarkingJob::RunCurrentTaskOnInterrupt() {
  {
    base::MutexGuard guard(&mutex_);
    // If the pending task already ran, it should have also cleared the
    // interrupt.
    DCHECK_NE(pending_task_id_, CancelableTaskManager::kInvalidTaskId);

    TryAbortResult abort_result =
        heap_->isolate()->cancelable_task_manager()->TryAbort(pending_task_id_);
    // The task must have been aborted successfully -- it can't be currently
    // running, since we're on the main thread, and it can't have already run,
    // since then it would have cleared the interrupt.
    DCHECK_EQ(abort_result, TryAbortResult::kTaskAborted);
  }

  // We're running in an interrupt, so there may be pointers on the stack.
  RunIncrementalMarkingJob(StackState::kMayContainHeapPointers);
}

void IncrementalMarkingJob::Task::RunInternal() {
  job_->RunIncrementalMarkingJob(stack_state_);
}

double IncrementalMarkingJob::CurrentTimeToTask() const {
  if (scheduled_time_ == 0.0) return 0.0;

  return heap_->MonotonicallyIncreasingTimeInMs() - scheduled_time_;
}

}  // namespace internal
}  // namespace v8
