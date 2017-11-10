// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_TASKRUNNER_H_
#define V8_LIBPLATFORM_DEFAULT_TASKRUNNER_H_

#include "include/libplatform/libplatform-export.h"
#include "include/libplatform/libplatform.h"
#include "include/v8-platform.h"
#include "src/base/compiler-specific.h"
#include "src/base/platform/semaphore.h"
#include "src/base/platform/time.h"
#include "src/libplatform/task-queue.h"

namespace base {
class Mutex;
}

namespace v8 {
namespace platform {

class Thread;
class WorkerThread;

class V8_PLATFORM_EXPORT DefaultForegroundTaskRunner
    : public NON_EXPORTED_BASE(TaskRunner) {
 public:
  using TimeFunction = double (*)();

  // The DefaultForegroundTaskRunner takes an optional {TimeFunction} as a
  // parameter so that tests can overwrite it.
  DefaultForegroundTaskRunner(IdleTaskSupport idle_task_support);

  void Terminate();

  void PostTask(std::unique_ptr<Task> task) override;

  void PostDelayedTask(std::unique_ptr<Task> task,
                       double delay_in_seconds) override;

  void PostIdleTask(std::unique_ptr<IdleTask> task) override;

  bool IdleTasksEnabled() override;

  std::unique_ptr<Task> PopTaskFromQueue();

  std::unique_ptr<IdleTask> PopTaskFromIdleQueue();

  void WaitForTask();

  void SetTimeFunctionForTesting(TimeFunction time_function) {
    time_function_ = time_function;
  }

 private:
  // The same as PostTask, but without taking the lock.
  void ScheduleTask(std::unique_ptr<Task> task);

  std::unique_ptr<Task> PopTaskFromDelayedQueue();

  bool terminated_ = false;
  base::Mutex lock_;
  base::Semaphore event_loop_control_;
  std::queue<std::unique_ptr<Task>> task_queue_;
  IdleTaskSupport idle_task_support_;
  std::queue<std::unique_ptr<IdleTask>> idle_task_queue_;

  // Some helper constructs for the {delayed_task_queue_}.
  using DelayedEntry = std::pair<double, std::unique_ptr<Task>>;
  // Define a comparison operator for the delayed_task_queue_ to make sure
  // that the unique_ptr in the DelayedEntry is not accessed in the priority
  // queue. This is necessary because we have to reset the unique_ptr when we
  // remove a DelayedEntry from the priority queue.
  struct DelayedEntryCompare {
    bool operator()(DelayedEntry& left, DelayedEntry& right) {
      return left.first > right.first;
    }
  };
  std::priority_queue<DelayedEntry, std::vector<DelayedEntry>,
                      DelayedEntryCompare>
      delayed_task_queue_;

  TimeFunction time_function_ = []() {
    return base::TimeTicks::HighResolutionNow().ToInternalValue() /
           static_cast<double>(base::Time::kMicrosecondsPerSecond);
  };
};

class V8_PLATFORM_EXPORT DefaultBackgroundTaskRunner
    : public NON_EXPORTED_BASE(TaskRunner) {
 public:
  DefaultBackgroundTaskRunner(uint32_t thread_pool_size);

  ~DefaultBackgroundTaskRunner();

  void Terminate();

  void PostTask(std::unique_ptr<Task> task) override;

  void PostDelayedTask(std::unique_ptr<Task> task,
                       double delay_in_seconds) override;

  void PostIdleTask(std::unique_ptr<IdleTask> task) override;

  bool IdleTasksEnabled() override;

 private:
  bool terminated_ = false;
  base::Mutex lock_;
  TaskQueue queue_;
  std::vector<std::unique_ptr<WorkerThread>> thread_pool_;
};
}  // namespace platform
}  // namespace v8
#endif  // V8_LIBPLATFORM_DEFAULT_TASKRUNNER_H_
