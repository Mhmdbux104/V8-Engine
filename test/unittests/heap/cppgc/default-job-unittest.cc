// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/default-job.h"

#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"
#include "src/base/sys-info.h"
#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {
class CppgcDefaultJobTest : public testing::TestWithPlatform {
 public:
  static const size_t kMaxTasks;
};
const size_t CppgcDefaultJobTest::kMaxTasks =
    v8::base::SysInfo::NumberOfProcessors() - 1;
}  // namespace

// Verify that Cancel() on a job stops running the worker task and causes
// current workers to yield.
TEST_F(CppgcDefaultJobTest, CancelJob) {
  // This Job notifies |threads_running| once started and loops until
  // ShouldYield() returns true, and then returns.
  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      {
        v8::base::MutexGuard guard(&mutex);
        worker_count++;
      }
      threads_running.NotifyOne();
      while (!delegate->ShouldYield()) {
      }
    }

    size_t GetMaxConcurrency(size_t /* worker_count */) const override {
      return kMaxTasks;
    }

    v8::base::Mutex mutex;
    v8::base::ConditionVariable threads_running;
    size_t worker_count = 0;
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  {
    v8::base::MutexGuard guard(&job_raw->mutex);
    while (job_raw->worker_count < kMaxTasks) {
      job_raw->threads_running.Wait(&job_raw->mutex);
    }
    EXPECT_EQ(kMaxTasks, job_raw->worker_count);
  }
  handle->Cancel();
  // Workers should return and this test should not hang.
}

// // Verify that Join() on a job contributes to max concurrency and waits for
// all
// // workers to return.
TEST_F(CppgcDefaultJobTest, JoinJobContributes) {
  // This Job notifies |threads_running| once started and blocks on a barrier
  // until kMaxTask + 1 threads reach that point, and then returns.
  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      v8::base::MutexGuard guard(&mutex);
      worker_count++;
      threads_running.NotifyAll();
      while (worker_count < kMaxTasks + 1) threads_running.Wait(&mutex);
      --max_concurrency;
    }

    size_t GetMaxConcurrency(size_t /* worker_count */) const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    v8::base::Mutex mutex;
    v8::base::ConditionVariable threads_running;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kMaxTasks + 1};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  // The main thread contributing is necessary for |worker_count| to reach
  // kMaxTask + 1 thus, Join() should not hang.
  handle->Join();
  EXPECT_EQ(0U, job_raw->max_concurrency);
}

// Verify that Join() on a job that uses |worker_count| eventually converges
// and doesn't hang.
TEST_F(CppgcDefaultJobTest, WorkerCount) {
  // This Job spawns a workers until the first worker task completes.
  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      v8::base::MutexGuard guard(&mutex);
      if (max_concurrency > 0) --max_concurrency;
    }

    size_t GetMaxConcurrency(size_t worker_count) const override {
      return worker_count + max_concurrency.load(std::memory_order_relaxed);
    }

    v8::base::Mutex mutex;
    std::atomic_size_t max_concurrency{kMaxTasks};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  // GetMaxConcurrency() eventually returns 0 thus, Join() should not hang.
  handle->Join();
  EXPECT_EQ(0U, job_raw->max_concurrency);
}

// Verify that calling NotifyConcurrencyIncrease() (re-)schedules tasks with the
// intended concurrency.
TEST_F(CppgcDefaultJobTest, JobNotifyConcurrencyIncrease) {
  static const size_t kHalfMaxTasks = kMaxTasks / 2;

  // This Job notifies |threads_running| once started and blocks on a barrier
  // until kMaxTask threads reach that point, and then returns.
  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      v8::base::MutexGuard guard(&mutex);
      worker_count++;
      threads_running.NotifyAll();
      // Wait synchronously until |kMaxTask| workers reach this point.
      while (worker_count < kMaxTasks) threads_running.Wait(&mutex);
      --max_concurrency;
    }

    size_t GetMaxConcurrency(size_t /* worker_count */) const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    v8::base::Mutex mutex;
    v8::base::ConditionVariable threads_running;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kHalfMaxTasks};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  {
    v8::base::MutexGuard guard(&job_raw->mutex);
    while (job_raw->worker_count < kHalfMaxTasks)
      job_raw->threads_running.Wait(&job_raw->mutex);
    EXPECT_EQ(kHalfMaxTasks, job_raw->worker_count);

    job_raw->max_concurrency = kMaxTasks;
  }
  handle->NotifyConcurrencyIncrease();
  handle->Join();
  EXPECT_EQ(0U, job_raw->max_concurrency);
}

// Verify that Join() doesn't contribute if the Job is already finished.
TEST_F(CppgcDefaultJobTest, FinishBeforeJoin) {
  // This Job notifies |threads_running| once started and returns.
  class JobTest : public JobTask {
   public:
    ~JobTest() override = default;

    void Run(JobDelegate* delegate) override {
      v8::base::MutexGuard guard(&mutex);
      worker_count++;
      // Assert that main thread doesn't contribute in this test.
      EXPECT_NE(main_thread_id, v8::base::OS::GetCurrentThreadId());
      worker_ran.NotifyAll();
      --max_concurrency;
    }

    size_t GetMaxConcurrency(size_t /* worker_count */) const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    const int main_thread_id = v8::base::OS::GetCurrentThreadId();
    v8::base::Mutex mutex;
    v8::base::ConditionVariable worker_ran;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kMaxTasks};
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  {
    v8::base::MutexGuard guard(&job_raw->mutex);
    while (job_raw->worker_count < kMaxTasks) {
      job_raw->worker_ran.Wait(&job_raw->mutex);
    }
    EXPECT_EQ(kMaxTasks, job_raw->worker_count);
  }

  handle->Join();
  EXPECT_EQ(0U, job_raw->max_concurrency);
}

// Verify that task ids are unique.
TEST_F(CppgcDefaultJobTest, GetTaskId) {
  static const size_t kHalfMaxTasks = kMaxTasks / 2;

  class JobTest : public JobTask {
   public:
    JobTest() {
      for (size_t i = 0; i < kMaxTasks; ++i) used_ids.push_back(false);
    }

    ~JobTest() override = default;

    // Run kMaxTasks threads and make sure all ids were unique. Then release
    // half the ids and run another kMaxTasks/2. Make sure the ids are still
    // unique. Use |used_ids| to check that all ids have been allocated.
    void Run(JobDelegate* delegate) override {
      v8::base::MutexGuard guard(&mutex);
      uint8_t id = delegate->GetTaskId();
      EXPECT_FALSE(used_ids[id]);
      used_ids[id] = true;
      worker_count++;
      threads_running.NotifyAll();
      if (worker_count <= kMaxTasks) {
        // First round of kMaxTasks threads.
        while (worker_count < kMaxTasks) threads_running.Wait(&mutex);
      } else {
        // Second round of kMaxTasks/2 threads.
        while (worker_count < 2 * kMaxTasks + kHalfMaxTasks)
          threads_running.Wait(&mutex);
      }
      if (id % 2 != 0) used_ids[id] = worker_count >= 2 * kMaxTasks;
      worker_count++;
      threads_running.NotifyAll();
      if (id % 2 != 0) return;
      while (worker_count < 2 * kMaxTasks + kHalfMaxTasks)
        threads_running.Wait(&mutex);
    }

    size_t GetMaxConcurrency(size_t /* worker_count */) const override {
      return max_concurrency.load(std::memory_order_relaxed);
    }

    v8::base::Mutex mutex;
    v8::base::ConditionVariable threads_running;
    size_t worker_count = 0;
    std::atomic_size_t max_concurrency{kMaxTasks};
    std::vector<bool> used_ids;
  };

  auto job = std::make_unique<JobTest>();
  JobTest* job_raw = job.get();
  std::unique_ptr<JobHandle> handle =
      GetPlatform().PostJob(TaskPriority::kUserVisible, std::move(job));
  handle->NotifyConcurrencyIncrease();

  {
    v8::base::MutexGuard guard(&job_raw->mutex);
    while (job_raw->worker_count < 2 * kMaxTasks) {
      job_raw->threads_running.Wait(&job_raw->mutex);
    }
  }
  // First round of threads finished. Start second round.
  handle->NotifyConcurrencyIncrease();

  handle->Join();

  for (size_t i = 0; i < kMaxTasks; ++i) {
    EXPECT_TRUE(job_raw->used_ids[i]);
  }
}

}  // namespace internal
}  // namespace cppgc
