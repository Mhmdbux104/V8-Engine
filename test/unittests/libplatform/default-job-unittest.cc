// Copyright 2014 the V8 project authors. All rights reserved.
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
  constexpr size_t kTooManyTasks = 1000;
  constexpr size_t kMaxTask = 4;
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

  JobTest job;
  auto handle = std::make_unique<DefaultJob>(platform(), &job);
  ASSERT_TRUE(handle && handle->Valid());
  handle->NotifyConcurrencyIncrease();

  {
    base::MutexGuard guard(&job.mutex);
    while (job.worker_count < kMaxTask) {
      job.threads_running.Wait(&job.mutex);
    }
    EXPECT_EQ(kMaxTask, job.worker_count);
  }
  handle->Cancel();
  EXPECT_FALSE(handle->Valid());
  // Workers should return and this test should not hang.
}

// Verify that Join() on a job contributes to max concurrency and waits for all
// workers to return.
TEST_F(DefaultJobTest, JoinJobContributes) {
  constexpr size_t kMaxTask = 4;
  platform()->SetThreadPoolSize(kMaxTask);

  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      base::MutexGuard guard(&mutex);
      worker_count++;
      threads_continue.NotifyAll();
      while (worker_count < max_concurrency) threads_continue.Wait(&mutex);
      EXPECT_EQ(max_concurrency, worker_count);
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

  JobTest job;
  auto handle = std::make_unique<DefaultJob>(platform(), &job);
  ASSERT_TRUE(handle && handle->Valid());
  handle->NotifyConcurrencyIncrease();

  handle->Join();
  EXPECT_FALSE(handle->Valid());
  EXPECT_EQ(0U, job.worker_count);
  EXPECT_EQ(0U, job.max_concurrency);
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
      EXPECT_EQ(max_concurrency, worker_count);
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

  JobTest job;
  auto handle = std::make_unique<DefaultJob>(platform(), &job);
  ASSERT_TRUE(handle && handle->Valid());
  handle->NotifyConcurrencyIncrease();

  {
    base::MutexGuard guard(&job.mutex);
    while (job.worker_count < kMaxTask / 2)
      job.threads_running.Wait(&job.mutex);
    EXPECT_EQ(kMaxTask / 2, job.worker_count);

    job.max_concurrency = kMaxTask;
  }
  handle->NotifyConcurrencyIncrease();
  handle->Join();
  EXPECT_FALSE(handle->Valid());
  EXPECT_EQ(0U, job.worker_count);
}

}  // namespace default_job_unittest
}  // namespace platform
}  // namespace v8
