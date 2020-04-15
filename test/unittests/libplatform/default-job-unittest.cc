// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/default-job.h"

#include "src/base/platform/condition-variable.h"
#include "src/libplatform/default-platform.h"
#include "testing/gmock/include/gmock/gmock.h"

namespace v8 {
namespace platform {
namespace default_job_unittest {

class DefaultJobTest : public ::testing::Test {
 public:
  DefaultPlatform* platform() { return &platform_; }

 private:
  DefaultPlatform platform_;
};

// Verify that Cancel() on a job stops running the worker task and causes
// current workers to yield.
TEST_F(DefaultJobTest, CancelJob) {
  static constexpr size_t kTooManyTasks = 1000;
  static constexpr size_t kMaxTask = 4;
  platform()->SetThreadPoolSize(kMaxTask);

  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      {
        base::MutexGuard guard(&mutex);
        worker_count++;
      }
      threads_running.NotifyOne();
      while (!delegate->ShouldYield()) {
      }
    }

    size_t GetMaxConcurrency() const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    base::Mutex mutex;
    base::ConditionVariable threads_running;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kTooManyTasks};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_ref = job.get();
  auto state =
      std::make_shared<DefaultJobState>(platform(), std::move(job), kMaxTask);
  state->NotifyConcurrencyIncrease();

  {
    base::MutexGuard guard(&job_ref->mutex);
    while (job_ref->worker_count < kMaxTask) {
      job_ref->threads_running.Wait(&job_ref->mutex);
    }
    EXPECT_EQ(kMaxTask, job_ref->worker_count);
  }
  state->CancelAndWait();
  // Workers should return and this test should not hang.
}

// Verify that Join() on a job contributes to max concurrency and waits for all
// workers to return.
TEST_F(DefaultJobTest, JoinJobContributes) {
  static constexpr size_t kMaxTask = 4;
  platform()->SetThreadPoolSize(kMaxTask);

  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      base::MutexGuard guard(&mutex);
      worker_count++;
      threads_continue.NotifyAll();
      while (worker_count < max_concurrency) threads_continue.Wait(&mutex);
      ASSERT_EQ(max_concurrency, worker_count);
      --max_concurrency;
      --worker_count;
    }

    size_t GetMaxConcurrency() const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    base::Mutex mutex;
    base::ConditionVariable threads_continue;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kMaxTask + 1};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_ref = job.get();
  auto state =
      std::make_shared<DefaultJobState>(platform(), std::move(job), kMaxTask);
  state->NotifyConcurrencyIncrease();

  state->Join();
  EXPECT_EQ(0U, job_ref->worker_count);
  EXPECT_EQ(0U, job_ref->max_concurrency);
}

// Verify that calling NotifyConcurrencyIncrease() (re-)schedule tasks with the
// intended concurrency.
TEST_F(DefaultJobTest, JobNotifyConcurrencyIncrease) {
  static constexpr size_t kMaxTask = 4;
  platform()->SetThreadPoolSize(kMaxTask);

  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      base::MutexGuard guard(&mutex);
      worker_count++;
      threads_running.NotifyAll();
      while (worker_count < kMaxTask && !continue_flag)
        threads_running.Wait(&mutex);
      continue_flag = true;
      ASSERT_EQ(max_concurrency, worker_count);
      --worker_count;
      --max_concurrency;
    }

    size_t GetMaxConcurrency() const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    base::Mutex mutex;
    base::ConditionVariable threads_running;
    bool continue_flag = false;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kMaxTask / 2};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_ref = job.get();
  auto state =
      std::make_shared<DefaultJobState>(platform(), std::move(job), kMaxTask);
  state->NotifyConcurrencyIncrease();

  {
    base::MutexGuard guard(&job_ref->mutex);
    while (job_ref->worker_count < kMaxTask / 2)
      job_ref->threads_running.Wait(&job_ref->mutex);
    EXPECT_EQ(kMaxTask / 2, job_ref->worker_count);

    job_ref->max_concurrency = kMaxTask;
  }
  state->NotifyConcurrencyIncrease();
  state->Join();
  EXPECT_EQ(0U, job_ref->worker_count);
}

}  // namespace default_job_unittest
}  // namespace platform
}  // namespace v8
