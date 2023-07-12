// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_INCREMENTAL_MARKING_JOB_H_
#define V8_HEAP_INCREMENTAL_MARKING_JOB_H_

#include "include/v8-isolate.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

class Heap;
class Isolate;

// The incremental marking job uses platform tasks to perform incremental
// marking steps. The job posts a foreground task that makes a small (~1ms)
// step and posts another task until the marking is completed.
class IncrementalMarkingJob final {
 public:
  explicit IncrementalMarkingJob(Heap* heap) V8_NOEXCEPT;

  void ScheduleTask();
  double CurrentTimeToTask() const;
  void RunCurrentTaskOnInterrupt();

 private:
  class Task;
  static constexpr double kDelayInSeconds = 10.0 / 1000.0;

  void RunIncrementalMarkingJob();

  Heap* heap_;
  base::Mutex mutex_;
  double scheduled_time_ = 0.0;
  CancelableTaskManager::Id pending_task_id_ =
      CancelableTaskManager::kInvalidTaskId;
  StackState pending_task_stack_state_;
  std::shared_ptr<v8::TaskRunner> foreground_task_runner_;
};
}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_INCREMENTAL_MARKING_JOB_H_
