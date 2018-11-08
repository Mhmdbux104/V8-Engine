// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/atomicops.h"
#include "src/base/platform/platform.h"
#include "src/cancelable-task.h"
#include "testing/gtest/include/gtest/gtest.h"


namespace v8 {
namespace internal {

namespace {

using ResultType = std::atomic<CancelableTaskManager::Id>;

class TestTask : public Task, public Cancelable {
 public:
  enum Mode { kDoNothing, kWaitTillCanceledAgain, kCheckNotRun };

  TestTask(CancelableTaskManager* manager, ResultType* result, Mode mode)
      : Cancelable(manager), result_(result), mode_(mode) {}

  // Task overrides.
  void Run() final {
    if (TryRun()) {
      RunInternal();
    }
  }

 private:
  void RunInternal() {
    result_->store(id());

    switch (mode_) {
      case kWaitTillCanceledAgain:
        // Simple busy wait until the main thread tried to cancel.
        while (CancelAttempts() == 0) {
        }
        break;
      case kCheckNotRun:
        // Check that we never execute {RunInternal}.
        EXPECT_TRUE(false);
        break;
      default:
        break;
    }
  }

  ResultType* const result_;
  const Mode mode_;
};

class SequentialRunner {
 public:
  explicit SequentialRunner(std::unique_ptr<TestTask> task)
      : task_(std::move(task)) {}

  void Run() {
    task_->Run();
    task_.reset();
  }

 private:
  std::unique_ptr<TestTask> task_;
};

class ThreadedRunner final : public base::Thread {
 public:
  explicit ThreadedRunner(std::unique_ptr<TestTask> task)
      : Thread(Options("runner thread")), task_(std::move(task)) {}

  void Run() override {
    task_->Run();
    task_.reset();
  }

 private:
  std::unique_ptr<TestTask> task_;
};

class CancelableTaskManagerTest : public ::testing::Test {
 public:
  CancelableTaskManager* manager() { return &manager_; }

  std::unique_ptr<TestTask> NewTask(
      ResultType* result, TestTask::Mode mode = TestTask::kDoNothing) {
    return base::make_unique<TestTask>(&manager_, result, mode);
  }

 private:
  CancelableTaskManager manager_;
};

}  // namespace

TEST_F(CancelableTaskManagerTest, EmptyCancelableTaskManager) {
  manager()->CancelAndWait();
}

TEST_F(CancelableTaskManagerTest, SequentialCancelAndWait) {
  ResultType result1{0};
  auto task1 = NewTask(&result1, TestTask::kCheckNotRun);
  SequentialRunner runner1(std::move(task1));
  EXPECT_EQ(result1, 0u);
  manager()->CancelAndWait();
  EXPECT_EQ(result1, 0u);
  runner1.Run();
  EXPECT_EQ(result1, 0u);
}

TEST_F(CancelableTaskManagerTest, SequentialMultipleTasks) {
  ResultType result1{0};
  ResultType result2{0};
  auto task1 = NewTask(&result1);
  auto task2 = NewTask(&result2);
  EXPECT_EQ(task1->id(), 1u);
  EXPECT_EQ(task2->id(), 2u);
  SequentialRunner runner1(std::move(task1));
  SequentialRunner runner2(std::move(task2));

  EXPECT_EQ(result1, 0u);
  runner1.Run();
  EXPECT_EQ(result1, 1u);

  EXPECT_EQ(result2, 0u);
  runner2.Run();
  EXPECT_EQ(result2, 2u);

  manager()->CancelAndWait();
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(1));
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(2));
}

TEST_F(CancelableTaskManagerTest, ThreadedMultipleTasksStarted) {
  ResultType result1{0};
  ResultType result2{0};
  auto task1 = NewTask(&result1, TestTask::kWaitTillCanceledAgain);
  auto task2 = NewTask(&result2, TestTask::kWaitTillCanceledAgain);
  ThreadedRunner runner1(std::move(task1));
  ThreadedRunner runner2(std::move(task2));
  runner1.Start();
  runner2.Start();
  // Busy wait on result to make sure both tasks are done.
  while (result1.load() == 0 || result2.load() == 0) {
  }
  manager()->CancelAndWait();
  runner1.Join();
  runner2.Join();
  EXPECT_EQ(result1, 1u);
  EXPECT_EQ(result2, 2u);
}

TEST_F(CancelableTaskManagerTest, ThreadedMultipleTasksNotRun) {
  ResultType result1{0};
  ResultType result2{0};
  auto task1 = NewTask(&result1, TestTask::kCheckNotRun);
  auto task2 = NewTask(&result2, TestTask::kCheckNotRun);
  ThreadedRunner runner1(std::move(task1));
  ThreadedRunner runner2(std::move(task2));
  manager()->CancelAndWait();
  // Tasks are canceled, hence the runner will bail out and not update result.
  runner1.Start();
  runner2.Start();
  runner1.Join();
  runner2.Join();
  EXPECT_EQ(result1, 0u);
  EXPECT_EQ(result2, 0u);
}

TEST_F(CancelableTaskManagerTest, RemoveBeforeCancelAndWait) {
  ResultType result1{0};
  auto task1 = NewTask(&result1, TestTask::kCheckNotRun);
  CancelableTaskManager::Id id = task1->id();
  ThreadedRunner runner1(std::move(task1));
  EXPECT_EQ(id, 1u);
  EXPECT_EQ(TryAbortResult::kTaskAborted, manager()->TryAbort(id));
  runner1.Start();
  runner1.Join();
  manager()->CancelAndWait();
  EXPECT_EQ(result1, 0u);
}

TEST_F(CancelableTaskManagerTest, RemoveAfterCancelAndWait) {
  ResultType result1{0};
  auto task1 = NewTask(&result1);
  CancelableTaskManager::Id id = task1->id();
  ThreadedRunner runner1(std::move(task1));
  EXPECT_EQ(id, 1u);
  runner1.Start();
  runner1.Join();
  manager()->CancelAndWait();
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(id));
  EXPECT_EQ(result1, 1u);
}

TEST_F(CancelableTaskManagerTest, RemoveUnmanagedId) {
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(1));
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(2));
  manager()->CancelAndWait();
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(1));
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbort(3));
}

TEST_F(CancelableTaskManagerTest, EmptyTryAbortAll) {
  EXPECT_EQ(TryAbortResult::kTaskRemoved, manager()->TryAbortAll());
}

TEST_F(CancelableTaskManagerTest, ThreadedMultipleTasksNotRunTryAbortAll) {
  ResultType result1{0};
  ResultType result2{0};
  auto task1 = NewTask(&result1, TestTask::kCheckNotRun);
  auto task2 = NewTask(&result2, TestTask::kCheckNotRun);
  ThreadedRunner runner1(std::move(task1));
  ThreadedRunner runner2(std::move(task2));
  EXPECT_EQ(TryAbortResult::kTaskAborted, manager()->TryAbortAll());
  // Tasks are canceled, hence the runner will bail out and not update result.
  runner1.Start();
  runner2.Start();
  runner1.Join();
  runner2.Join();
  EXPECT_EQ(result1, 0u);
  EXPECT_EQ(result2, 0u);
}

TEST_F(CancelableTaskManagerTest, ThreadedMultipleTasksStartedTryAbortAll) {
  ResultType result1{0};
  ResultType result2{0};
  auto task1 = NewTask(&result1, TestTask::kWaitTillCanceledAgain);
  auto task2 = NewTask(&result2, TestTask::kWaitTillCanceledAgain);
  ThreadedRunner runner1(std::move(task1));
  ThreadedRunner runner2(std::move(task2));
  runner1.Start();
  // Busy wait on result to make sure task1 is done.
  while (result1.load() == 0) {
  }
  EXPECT_EQ(TryAbortResult::kTaskRunning, manager()->TryAbortAll());
  runner2.Start();
  runner1.Join();
  runner2.Join();
  EXPECT_EQ(result1, 1u);
  EXPECT_EQ(result2, 0u);
}

}  // namespace internal
}  // namespace v8
