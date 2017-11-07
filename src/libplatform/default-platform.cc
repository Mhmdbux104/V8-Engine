// Copyright 2013 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/default-platform.h"

#include <algorithm>
#include <queue>

#include "include/libplatform/libplatform.h"
#include "src/base/debug/stack_trace.h"
#include "src/base/logging.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/time.h"
#include "src/base/sys-info.h"
#include "src/libplatform/default-taskrunner.h"

namespace v8 {
namespace platform {

namespace {

void PrintStackTrace() {
  v8::base::debug::StackTrace trace;
  trace.Print();
  // Avoid dumping duplicate stack trace on abort signal.
  v8::base::debug::DisableSignalStackDump();
}

}  // namespace

std::unique_ptr<v8::Platform> CreateDefaultPlatform(
    int thread_pool_size, IdleTaskSupport idle_task_support,
    InProcessStackDumping in_process_stack_dumping,
    std::unique_ptr<v8::TracingController> tracing_controller) {
  if (in_process_stack_dumping == InProcessStackDumping::kEnabled) {
    v8::base::debug::EnableInProcessStackDumping();
  }
  std::unique_ptr<DefaultPlatform> platform(
      new DefaultPlatform(idle_task_support, std::move(tracing_controller)));
  platform->SetThreadPoolSize(thread_pool_size);
  platform->EnsureInitialized();
  return std::move(platform);
}

bool PumpMessageLoop(v8::Platform* platform, v8::Isolate* isolate,
                     MessageLoopBehavior behavior) {
  return static_cast<DefaultPlatform*>(platform)->PumpMessageLoop(isolate,
                                                                  behavior);
}

void EnsureEventLoopInitialized(v8::Platform* platform, v8::Isolate* isolate) {
  static_cast<DefaultPlatform*>(platform)->EnsureTaskRunnerInitialized(isolate);
}

void RunIdleTasks(v8::Platform* platform, v8::Isolate* isolate,
                  double idle_time_in_seconds) {
  static_cast<DefaultPlatform*>(platform)->RunIdleTasks(isolate,
                                                        idle_time_in_seconds);
}

void SetTracingController(
    v8::Platform* platform,
    std::unique_ptr<v8::platform::tracing::TracingController>
        tracing_controller) {
  static_cast<DefaultPlatform*>(platform)->SetTracingController(
      std::move(tracing_controller));
}

const int DefaultPlatform::kMaxThreadPoolSize = 8;

DefaultPlatform::DefaultPlatform(
    IdleTaskSupport idle_task_support,
    std::unique_ptr<v8::TracingController> tracing_controller,
    TimeFunction time_function)
    : thread_pool_size_(0),
      idle_task_support_(idle_task_support),
      tracing_controller_(std::move(tracing_controller)),
      time_function_(time_function) {
  if (!tracing_controller_) {
    tracing::TracingController* controller = new tracing::TracingController();
    controller->Initialize(nullptr);
    tracing_controller_.reset(controller);
  }
}

DefaultPlatform::~DefaultPlatform() {
  if (background_taskrunner_) background_taskrunner_->Terminate();
  for (auto it : foreground_taskrunner_map_) {
    it.second->Terminate();
  }
}

void DefaultPlatform::SetThreadPoolSize(int thread_pool_size) {
  base::LockGuard<base::Mutex> guard(&lock_);
  DCHECK_GE(thread_pool_size, 0);
  if (thread_pool_size < 1) {
    thread_pool_size = base::SysInfo::NumberOfProcessors() - 1;
  }
  thread_pool_size_ =
      std::max(std::min(thread_pool_size, kMaxThreadPoolSize), 1);
}

void DefaultPlatform::EnsureInitialized() {
  base::LockGuard<base::Mutex> guard(&lock_);
  if (!background_taskrunner_) {
    background_taskrunner_ =
        std::make_shared<DefaultBackgroundTaskRunner>(thread_pool_size_);
  }
}

void DefaultPlatform::EnsureTaskRunnerInitialized(v8::Isolate* isolate) {
  base::LockGuard<base::Mutex> guard(&lock_);
  if (foreground_taskrunner_map_.find(isolate) ==
      foreground_taskrunner_map_.end()) {
    foreground_taskrunner_map_.insert(
        std::make_pair(isolate, std::make_shared<DefaultForegroundTaskRunner>(
                                    idle_task_support_, time_function_)));
  }
}

std::unique_ptr<Task> DefaultPlatform::PopTaskInMainThreadQueue(
    v8::Isolate* isolate) {
  auto it = foreground_taskrunner_map_.find(isolate);
  if (it == foreground_taskrunner_map_.end()) return nullptr;
  std::shared_ptr<DefaultForegroundTaskRunner>& taskrunner = it->second;
  return taskrunner->PopTaskFromQueue();
}

std::unique_ptr<Task> DefaultPlatform::PopTaskInMainThreadDelayedQueue(
    v8::Isolate* isolate) {
  auto it = foreground_taskrunner_map_.find(isolate);
  if (it == foreground_taskrunner_map_.end()) return nullptr;
  std::shared_ptr<DefaultForegroundTaskRunner>& taskrunner = it->second;
  return taskrunner->PopTaskFromDelayedQueue();
}

std::unique_ptr<IdleTask> DefaultPlatform::PopTaskInMainThreadIdleQueue(
    v8::Isolate* isolate) {
  auto it = foreground_taskrunner_map_.find(isolate);
  if (it == foreground_taskrunner_map_.end()) return nullptr;
  std::shared_ptr<DefaultForegroundTaskRunner>& taskrunner = it->second;
  return taskrunner->PopTaskFromIdleQueue();
}

void DefaultPlatform::WaitForForegroundWork(v8::Isolate* isolate) {
  foreground_taskrunner_map_[isolate]->WaitForTask();
}

bool DefaultPlatform::PumpMessageLoop(v8::Isolate* isolate,
                                      MessageLoopBehavior behavior) {
  if (foreground_taskrunner_map_.find(isolate) ==
      foreground_taskrunner_map_.end()) {
    return behavior == MessageLoopBehavior::kWaitForWork;
  }

  if (behavior == MessageLoopBehavior::kWaitForWork) {
    WaitForForegroundWork(isolate);
  }
  std::unique_ptr<Task> task;
  {
    base::LockGuard<base::Mutex> guard(
        foreground_taskrunner_map_[isolate]->lock());

    // Move delayed tasks that hit their deadline to the main queue.
    task = PopTaskInMainThreadDelayedQueue(isolate);
    while (task) {
      foreground_taskrunner_map_[isolate]->ScheduleTask(std::move(task));
      task = PopTaskInMainThreadDelayedQueue(isolate);
    }

    task = PopTaskInMainThreadQueue(isolate);

    if (!task) {
      return behavior == MessageLoopBehavior::kWaitForWork;
    }
  }
  task->Run();
  return true;
}

void DefaultPlatform::RunIdleTasks(v8::Isolate* isolate,
                                   double idle_time_in_seconds) {
  if (foreground_taskrunner_map_.find(isolate) ==
      foreground_taskrunner_map_.end())
    return;
  DCHECK_EQ(IdleTaskSupport::kEnabled, idle_task_support_);
  double deadline_in_seconds =
      MonotonicallyIncreasingTime() + idle_time_in_seconds;
  while (deadline_in_seconds > MonotonicallyIncreasingTime()) {
    {
      std::unique_ptr<IdleTask> task;
      {
        base::LockGuard<base::Mutex> guard(
            foreground_taskrunner_map_[isolate]->lock());
        task = PopTaskInMainThreadIdleQueue(isolate);
      }
      if (!task) return;
      task->Run(deadline_in_seconds);
    }
  }
}

namespace {
// A wrapper for the TaskRunner to comply with the platform API interface. The
// TaskRunner has to be returned as a unique_ptr but is available as a
// shared_ptr on the default platform.
class TaskRunnerWrapper : public NON_EXPORTED_BASE(TaskRunner) {
 public:
  TaskRunnerWrapper(std::shared_ptr<TaskRunner> taskrunner)
      : taskrunner_(taskrunner) {}

  void PostTask(std::unique_ptr<Task> task) override {
    taskrunner_->PostTask(std::move(task));
  }

  void PostDelayedTask(std::unique_ptr<Task> task,
                       double delay_in_seconds) override {
    taskrunner_->PostDelayedTask(std::move(task), delay_in_seconds);
  }

  void PostIdleTask(std::unique_ptr<IdleTask> task) override {
    taskrunner_->PostIdleTask(std::move(task));
  }

  bool IdleTasksEnabled() override { return taskrunner_->IdleTasksEnabled(); }

 private:
  std::shared_ptr<TaskRunner> taskrunner_;
};
}  // namespace

std::unique_ptr<TaskRunner> DefaultPlatform::GetForegroundTaskRunner(
    v8::Isolate* isolate) {
  EnsureTaskRunnerInitialized(isolate);
  return base::make_unique<TaskRunnerWrapper>(
      foreground_taskrunner_map_[isolate]);
}

std::unique_ptr<TaskRunner> DefaultPlatform::GetBackgroundTaskRunner(
    v8::Isolate*) {
  EnsureInitialized();
  return base::make_unique<TaskRunnerWrapper>(background_taskrunner_);
}

void DefaultPlatform::CallOnBackgroundThread(Task* task,
                                             ExpectedRuntime expected_runtime) {
  EnsureInitialized();
  background_taskrunner_->PostTask(std::unique_ptr<Task>(task));
}

void DefaultPlatform::CallOnForegroundThread(v8::Isolate* isolate, Task* task) {
  GetForegroundTaskRunner(isolate)->PostTask(std::unique_ptr<Task>(task));
}


void DefaultPlatform::CallDelayedOnForegroundThread(Isolate* isolate,
                                                    Task* task,
                                                    double delay_in_seconds) {
  GetForegroundTaskRunner(isolate)->PostDelayedTask(std::unique_ptr<Task>(task),
                                                    delay_in_seconds);
}

void DefaultPlatform::CallIdleOnForegroundThread(Isolate* isolate,
                                                 IdleTask* task) {
  GetForegroundTaskRunner(isolate)->PostIdleTask(
      std::unique_ptr<IdleTask>(task));
}

bool DefaultPlatform::IdleTasksEnabled(Isolate* isolate) {
  return idle_task_support_ == IdleTaskSupport::kEnabled;
}

double DefaultPlatform::MonotonicallyIncreasingTime() {
  return time_function_();
}

double DefaultPlatform::CurrentClockTimeMillis() {
  return base::OS::TimeCurrentMillis();
}

TracingController* DefaultPlatform::GetTracingController() {
  return tracing_controller_.get();
}

void DefaultPlatform::SetTracingController(
    std::unique_ptr<v8::TracingController> tracing_controller) {
  DCHECK_NOT_NULL(tracing_controller.get());
  tracing_controller_ = std::move(tracing_controller);
}

size_t DefaultPlatform::NumberOfAvailableBackgroundThreads() {
  return static_cast<size_t>(thread_pool_size_);
}

Platform::StackTracePrinter DefaultPlatform::GetStackTracePrinter() {
  return PrintStackTrace;
}

}  // namespace platform
}  // namespace v8
