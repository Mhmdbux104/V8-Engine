// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_INCREMENTAL_MARKING_JOB_H_
#define V8_HEAP_INCREMENTAL_MARKING_JOB_H_

#include <memory>

#include "include/v8-platform.h"
#include "src/base/optional.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/tasks/cancelable-task.h"

namespace v8::internal {

class Heap;
class Isolate;

// The incremental marking job uses platform tasks to perform incremental
// marking actions (start, step, finalize). The job posts regular foreground
// tasks or delayed foreground tasks if marking progress allows.
class IncrementalMarkingJob final {
 public:
  enum class TaskType {
    kNormal,
    kPending,
  };

  explicit IncrementalMarkingJob(Heap* heap);

  IncrementalMarkingJob(const IncrementalMarkingJob&) = delete;
  IncrementalMarkingJob& operator=(const IncrementalMarkingJob&) = delete;

  // Schedules a task with a given `task_type`. Safe to be called from any
  // thread.
  void ScheduleTask(TaskType task_type = TaskType::kNormal,
                    base::TimeDelta delay = base::TimeDelta());

  // Schedules a low priority finalization task. The task will only try to
  // finalize incremental marking and otherwise bail out.
  void ScheduleLowPriorityFinalizationTask(base::TimeDelta max_delay);

  // Returns a weighted average of time to task. For delayed tasks the time to
  // task is only recorded after the initial delay. In case a task is currently
  // running, it is added to the average.
  base::Optional<v8::base::TimeDelta> AverageTimeToTask() const;

  base::Optional<v8::base::TimeDelta> CurrentTimeToTask() const;

 private:
  class LowPriorityFinalizationTask;
  class Task;

  Heap* const heap_;
  const std::shared_ptr<v8::TaskRunner> foreground_task_runner_;
  const std::shared_ptr<v8::TaskRunner> low_priority_foreground_task_runner_;
  mutable base::Mutex mutex_;
  v8::base::TimeTicks scheduled_time_;
  base::Optional<TaskType> pending_task_;
  CancelableTaskManager::Id pending_task_id_ =
      CancelableTaskManager::kInvalidTaskId;
  bool pending_low_priority_finalization_task_ = false;
};

constexpr const char* ToString(IncrementalMarkingJob::TaskType task_type) {
  switch (task_type) {
    case IncrementalMarkingJob::TaskType::kNormal:
      return "normal";
    case IncrementalMarkingJob::TaskType::kPending:
      return "pending";
  }
}

}  // namespace v8::internal

#endif  // V8_HEAP_INCREMENTAL_MARKING_JOB_H_
