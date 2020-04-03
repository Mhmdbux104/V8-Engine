// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_JOB_H_
#define V8_LIBPLATFORM_DEFAULT_JOB_H_

#include <atomic>

#include "include/libplatform/libplatform-export.h"
#include "include/v8-platform.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"

namespace v8 {
namespace platform {

class V8_PLATFORM_EXPORT DefaultJob : public JobHandle, public JobDelegate {
 public:
  // Simply creating a DefaultJob doesn't schedule it.
  // NotifyConcurrencyIncrease() needs to be called to start running.
  DefaultJob(Platform* platform, JobTask* job_task)
      : platform_(platform),
        job_task_(job_task),
        num_worker_threads_(platform_->NumberOfWorkerThreads()) {}
  ~DefaultJob() override;

  void NotifyConcurrencyIncrease() override;
  bool ShouldYield() override {
    // Thread-safe but may return an outdated result.
    return is_canceled_.load(std::memory_order_relaxed);
  }
  void Join() override;
  void Cancel() override;
  bool Valid() override { return job_task_ != nullptr; }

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
  JobTask* job_task_;

  // All members below are protected by |mutex_|.
  base::Mutex mutex_;
  // Number of workers running a task from this job.
  size_t worker_count_ = 0;
  // Indicates if the job is canceled.
  std::atomic_bool is_canceled_{false};
  // Number of worker threads available to schedule to worker task.
  size_t num_worker_threads_;
  // Signaled when a worker returns.
  base::ConditionVariable worker_released_condition_;
};

}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_DEFAULT_JOB_H_
