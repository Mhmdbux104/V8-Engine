// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/heap/cppgc/test-platform.h"

#include "src/base/platform/platform.h"
#include "src/base/platform/time.h"

namespace cppgc {
namespace internal {
namespace testing {

void TestTaskRunner::PostTask(std::unique_ptr<v8::Task> task) {
  tasks_.push_back(std::move(task));
}

void TestTaskRunner::PostNonNestableTask(std::unique_ptr<v8::Task> task) {
  PostTask(std::move(task));
}

void TestTaskRunner::PostDelayedTask(std::unique_ptr<v8::Task> task, double) {
  PostTask(std::move(task));
}

void TestTaskRunner::PostNonNestableDelayedTask(std::unique_ptr<v8::Task> task,
                                                double) {
  PostTask(std::move(task));
}

void TestTaskRunner::PostIdleTask(std::unique_ptr<v8::IdleTask> task) {
  idle_tasks_.push_back(std::move(task));
}

void TestTaskRunner::RunUntilIdle() {
  for (auto& task : tasks_) {
    task->Run();
  }
  tasks_.clear();

  for (auto& task : idle_tasks_) {
    task->Run(std::numeric_limits<double>::infinity());
  }
  idle_tasks_.clear();
}

class TestJobHandle : public v8::JobHandle, private v8::base::Thread {
 public:
  explicit TestJobHandle(std::unique_ptr<v8::JobTask> task)
      : Thread(Options("job-thread")), task_(std::move(task)) {
    const bool success = Start();
    USE(success);
  }

  void NotifyConcurrencyIncrease() override {}

  void Join() override { Thread::Join(); }

  void Cancel() override { Join(); }

  bool IsRunning() override { return true; }

 private:
  void Run() override {
    class JobDelegate : public v8::JobDelegate {
     public:
      bool ShouldYield() override { return false; }
      void NotifyConcurrencyIncrease() override {}
    } delegate;

    if (task_) task_->Run(&delegate);
  }

  std::unique_ptr<v8::JobTask> task_;
};

TestPlatform::TestPlatform()
    : foreground_task_runner_(std::make_unique<TestTaskRunner>()) {}

TestPlatform::~TestPlatform() V8_NOEXCEPT { WaitAllBackgroundTasks(); }

void TestPlatform::CallOnWorkerThread(std::unique_ptr<v8::Task> task) {
  auto thread = std::make_unique<WorkerThread>(std::move(task));
  if (thread->Start()) {
    threads_.push_back(std::move(thread));
  }
}

void TestPlatform::CallDelayedOnWorkerThread(std::unique_ptr<v8::Task> task,
                                             double) {
  CallOnWorkerThread(std::move(task));
}

std::unique_ptr<v8::JobHandle> TestPlatform::PostJob(
    v8::TaskPriority, std::unique_ptr<v8::JobTask> job_task) {
  return std::make_unique<TestJobHandle>(std::move(job_task));
}

double TestPlatform::MonotonicallyIncreasingTime() {
  return v8::base::TimeTicks::HighResolutionNow().ToInternalValue() /
         static_cast<double>(v8::base::Time::kMicrosecondsPerSecond);
}

double TestPlatform::CurrentClockTimeMillis() {
  return v8::base::OS::TimeCurrentMillis();
}

void TestPlatform::WaitAllForegroundTasks() {
  foreground_task_runner_->RunUntilIdle();
}

void TestPlatform::WaitAllBackgroundTasks() {
  for (auto& thread : threads_) {
    thread->Join();
  }
  threads_.clear();
}

}  // namespace testing
}  // namespace internal
}  // namespace cppgc
