// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_JOB_H_
#define V8_LIBPLATFORM_DEFAULT_JOB_H_

#include <atomic>
#include <memory>

#include "include/libplatform/libplatform-export.h"
#include "include/v8-platform.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"

namespace v8 {
namespace platform {

class V8_PLATFORM_EXPORT DefaultJobState
    : NON_EXPORTED_BASE(public JobDelegate),
      public std::enable_shared_from_this<DefaultJobState> {
 public:
  DefaultJobState(Platform* platform, std::unique_ptr<JobTask> job_task)
      : platform_(platform),
        job_task_(std::move(job_task)),
        num_worker_threads_(platform_->NumberOfWorkerThreads()) {}
  virtual ~DefaultJobState();

  void NotifyConcurrencyIncrease() override;
  bool ShouldYield() override {
    // Thread-safe but may return an outdated result.
    return is_canceled_.load(std::memory_order_relaxed);
  }

  void Join();
  void CancelAndWait();
  void CancelAndDetach();

  bool WillRunTask();
  bool DidRunTask();

 private:
  // Called from the joining thread. Waits for the worker count to be below or
  // equal to max concurrency (will happen when a worker calls
  // DidRunTask()). Returns true if the joining thread should run a task, or
  // false if joining was completed and all other workers returned because
  // there's no work remaining.
  bool WaitForParticipationOpportunityLockRequired();

  Platform* const platform_;
  std::unique_ptr<JobTask> job_task_;

  // All members below are protected by |mutex_|.
  base::Mutex mutex_;
  // Number of workers running this job.
  size_t active_workers_ = 0;
  // Number of posted tasks that aren't running this job yet.
  size_t pending_tasks_ = 0;
  // Indicates if the job is canceled.
  std::atomic_bool is_canceled_{false};
  // Number of worker threads available to schedule to worker task.
  size_t num_worker_threads_;
  // Signaled when a worker returns.
  base::ConditionVariable worker_released_condition_;
};

// Multiple inheritance can be used because JobDelegate is a pure interface.
class V8_PLATFORM_EXPORT DefaultJobHandle : public JobHandle {
 public:
  // Simply creating a DefaultJob doesn't schedule it.
  // NotifyConcurrencyIncrease() needs to be called to start running.
  explicit DefaultJobHandle(std::shared_ptr<DefaultJobState> state)
      : state_(std::move(state)) {}
  ~DefaultJobHandle() override = default;

  void NotifyConcurrencyIncrease() override {
    state_->NotifyConcurrencyIncrease();
  }

  void Join() override {
    state_->Join();
    state_ = nullptr;
  }
  void Cancel() override {
    state_->CancelAndWait();
    state_ = nullptr;
  }
  bool Valid() override { return state_ != nullptr; }
  void Detach() override { state_ = nullptr; }
  void CancelAndDetach() override {
    state_->CancelAndDetach();
    state_ = nullptr;
  }

 private:
  std::shared_ptr<DefaultJobState> state_;

  DISALLOW_COPY_AND_ASSIGN(DefaultJobHandle);
};

class DefaultJobWorker : public Task {
 public:
  DefaultJobWorker(std::shared_ptr<DefaultJobState> state, JobTask* job_task)
      : state_(std::move(state)), job_task_(job_task) {}
  ~DefaultJobWorker() override = default;

  void Run() override {
    if (!state_->WillRunTask()) return;
    do {
      job_task_->Run(state_.get());
    } while (state_->DidRunTask());
  }

 private:
  friend class DefaultJob;

  std::shared_ptr<DefaultJobState> state_;
  JobTask* job_task_;

  DISALLOW_COPY_AND_ASSIGN(DefaultJobWorker);
};

}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_DEFAULT_JOB_H_
