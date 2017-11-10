// Copyright 2013 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_PLATFORM_H_
#define V8_LIBPLATFORM_DEFAULT_PLATFORM_H_

#include <functional>
#include <map>
#include <memory>
#include <queue>
#include <vector>

#include "include/libplatform/libplatform-export.h"
#include "include/libplatform/libplatform.h"
#include "include/libplatform/v8-tracing.h"
#include "include/v8-platform.h"
#include "src/base/compiler-specific.h"
#include "src/base/macros.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"

namespace v8 {
namespace platform {

class Thread;
class WorkerThread;
class DefaultForegroundTaskRunner;
class DefaultBackgroundTaskRunner;

class V8_PLATFORM_EXPORT DefaultPlatform : public NON_EXPORTED_BASE(Platform) {
 public:
  using TimeFunction = double (*)();
  // The DefaultPlatform takes an optional {TimeFunction} as a parameter so that
  // tests can overwrite it.
  explicit DefaultPlatform(
      IdleTaskSupport idle_task_support = IdleTaskSupport::kDisabled,
      std::unique_ptr<v8::TracingController> tracing_controller = {});

  virtual ~DefaultPlatform();

  void SetThreadPoolSize(int thread_pool_size);

  void EnsureBackgroundTaskRunnerExists();

  void EnsureForegroundTaskRunnerExists(v8::Isolate* isolate);

  bool PumpMessageLoop(
      v8::Isolate* isolate,
      MessageLoopBehavior behavior = MessageLoopBehavior::kDoNotWait);

  void RunIdleTasks(v8::Isolate* isolate, double idle_time_in_seconds);

  void SetTracingController(
      std::unique_ptr<v8::TracingController> tracing_controller);

  static double DefaultTimeFunction() {
    return base::TimeTicks::HighResolutionNow().ToInternalValue() /
           static_cast<double>(base::Time::kMicrosecondsPerSecond);
  }

  void SetTimeFunctionForTesting(TimeFunction);

  // v8::Platform implementation.
  size_t NumberOfAvailableBackgroundThreads() override;
  std::unique_ptr<TaskRunner> GetForegroundTaskRunner(v8::Isolate*) override;
  std::unique_ptr<TaskRunner> GetBackgroundTaskRunner(v8::Isolate*) override;
  void CallOnBackgroundThread(Task* task,
                              ExpectedRuntime expected_runtime) override;
  void CallOnForegroundThread(v8::Isolate* isolate, Task* task) override;
  void CallDelayedOnForegroundThread(Isolate* isolate, Task* task,
                                     double delay_in_seconds) override;
  void CallIdleOnForegroundThread(Isolate* isolate, IdleTask* task) override;
  bool IdleTasksEnabled(Isolate* isolate) override;
  double MonotonicallyIncreasingTime() override;
  double CurrentClockTimeMillis() override;
  v8::TracingController* GetTracingController() override;
  StackTracePrinter GetStackTracePrinter() override;

 private:
  static const int kMaxThreadPoolSize;

  std::unique_ptr<Task> PopTaskInMainThreadQueue(v8::Isolate* isolate);

  void WaitForForegroundWork(v8::Isolate* isolate);
  void ScheduleOnForegroundThread(v8::Isolate* isolate, Task* task);

  base::Mutex lock_;
  int thread_pool_size_;
  IdleTaskSupport idle_task_support_;
  std::shared_ptr<DefaultBackgroundTaskRunner> background_taskrunner_;
  std::map<v8::Isolate*, std::shared_ptr<DefaultForegroundTaskRunner>>
      foreground_taskrunner_map_;

  std::unique_ptr<TracingController> tracing_controller_;

  TimeFunction time_function_ = []() {
    return base::TimeTicks::HighResolutionNow().ToInternalValue() /
           static_cast<double>(base::Time::kMicrosecondsPerSecond);
  };
  DISALLOW_COPY_AND_ASSIGN(DefaultPlatform);
};

}  // namespace platform
}  // namespace v8


#endif  // V8_LIBPLATFORM_DEFAULT_PLATFORM_H_
