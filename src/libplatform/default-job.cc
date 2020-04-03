// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/default-job.h"

namespace v8 {
namespace platform {

class JobWorker : public Task {
 public:
  JobWorker(DefaultJob* job, JobTask* job_task)
      : job_(job), job_task_(job_task) {}
  ~JobWorker() override = default;

  void Run() override {
    if (!job_->WillRunTask()) return;
    do {
      job_task_->Run(job_);
    } while (job_->DidRunTask());
  }

 private:
  DefaultJob* job_;
  JobTask* job_task_;
};

DefaultJob::~DefaultJob() { DCHECK_EQ(nullptr, job_task_); }

void DefaultJob::NotifyConcurrencyIncrease() {
  if (is_canceled_.load(std::memory_order_relaxed)) return;

  size_t max_concurrency = job_task_->GetMaxConcurrency();
  size_t num_tasks_to_post = 0;
  {
    base::MutexGuard guard(&mutex_);
    num_tasks_to_post =
        std::min(max_concurrency, num_worker_threads_) - worker_count_;
  }
  // Post additional worker tasks to reach |max_concurrency|.
  for (size_t i = 0; i < num_tasks_to_post; ++i) {
    platform_->CallOnWorkerThread(std::make_unique<JobWorker>(this, job_task_));
  }
}

void DefaultJob::Join() {
  {
    base::MutexGuard guard(&mutex_);
    // Reserve a worker for the joining thread.
    ++num_worker_threads_;
    ++worker_count_;
    if (!WaitForParticipationOpportunityLockRequired()) {
      job_task_ = nullptr;
      return;
    }
  }
  while (true) {
    job_task_->Run(this);
    base::MutexGuard guard(&mutex_);
    if (!WaitForParticipationOpportunityLockRequired()) {
      break;
    }
  }
  job_task_ = nullptr;
}

void DefaultJob::Cancel() {
  {
    base::MutexGuard guard(&mutex_);
    is_canceled_.store(true, std::memory_order_relaxed);
    while (worker_count_ > 0) worker_released_condition_.Wait(&mutex_);
  }
  job_task_ = nullptr;
}

bool DefaultJob::WillRunTask() {
  if (is_canceled_.load(std::memory_order_relaxed)) return false;
  size_t max_concurrency = job_task_->GetMaxConcurrency();
  base::MutexGuard guard(&mutex_);
  if (worker_count_ >= std::min(max_concurrency, num_worker_threads_))
    return false;
  // Acquire current worker.
  ++worker_count_;
  return true;
}

bool DefaultJob::DidRunTask() {
  size_t max_concurrency = job_task_->GetMaxConcurrency();
  size_t num_tasks_to_post = 0;
  {
    base::MutexGuard guard(&mutex_);
    max_concurrency = std::min(max_concurrency, num_worker_threads_);
    if (is_canceled_.load(std::memory_order_relaxed) ||
        worker_count_ > max_concurrency) {
      // Release current worker and notify.
      --worker_count_;
      worker_released_condition_.NotifyAll();
      return false;
    }
    num_tasks_to_post = max_concurrency - worker_count_;
  }
  // Post additional worker tasks to reach |max_concurrency|.
  for (size_t i = 0; i < num_tasks_to_post; ++i) {
    platform_->CallOnWorkerThread(std::make_unique<JobWorker>(this, job_task_));
  }
  return true;
}

bool DefaultJob::WaitForParticipationOpportunityLockRequired() {
  size_t max_concurrency =
      std::min(job_task_->GetMaxConcurrency(), num_worker_threads_);
  while (worker_count_ > max_concurrency && worker_count_ > 1) {
    worker_released_condition_.Wait(&mutex_);
    max_concurrency =
        std::min(job_task_->GetMaxConcurrency(), num_worker_threads_);
  }
  if (max_concurrency > 0) return true;
  DCHECK_EQ(1U, worker_count_);
  return false;
}

}  // namespace platform
}  // namespace v8
