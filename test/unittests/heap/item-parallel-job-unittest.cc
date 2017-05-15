// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/item-parallel-job.h"

#include "src/isolate.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

class ItemParallelJobTest : public TestWithIsolate {
 public:
  ItemParallelJobTest() : parallel_job_semaphore_(0) {}

  base::Semaphore* parallel_job_semaphore() { return &parallel_job_semaphore_; }

 private:
  base::Semaphore parallel_job_semaphore_;
  DISALLOW_COPY_AND_ASSIGN(ItemParallelJobTest);
};

namespace {

class EmptyTask : public ItemParallelJob::Task {
 public:
  explicit EmptyTask(Isolate* isolate, bool* did_run)
      : ItemParallelJob::Task(isolate), did_run_(did_run) {}

  void RunInParallel() override { *did_run_ = true; }

 private:
  bool* did_run_;
};

class SimpleItem : public ItemParallelJob::Item {
 public:
  explicit SimpleItem(bool* was_processed)
      : ItemParallelJob::Item(), was_processed_(was_processed) {}
  void Process() { *was_processed_ = true; }

 private:
  bool* was_processed_;
};

class EagerTask : public ItemParallelJob::Task {
 public:
  explicit EagerTask(Isolate* isolate) : ItemParallelJob::Task(isolate) {}

  void RunInParallel() override {
    SimpleItem* item = nullptr;
    while ((item = GetItem<SimpleItem>()) != nullptr) {
      item->Process();
      item->MarkFinished();
    }
  }
};

class TaskProcessingOneItem : public ItemParallelJob::Task {
 public:
  explicit TaskProcessingOneItem(Isolate* isolate)
      : ItemParallelJob::Task(isolate) {}

  void RunInParallel() override {
    SimpleItem* item = GetItem<SimpleItem>();
    EXPECT_NE(nullptr, item);
    item->Process();
    item->MarkFinished();
  }
};

}  // namespace

TEST_F(ItemParallelJobTest, EmptyTaskRuns) {
  bool did_run = false;
  ItemParallelJob job(i_isolate()->cancelable_task_manager(),
                      parallel_job_semaphore());
  job.AddTask(new EmptyTask(i_isolate(), &did_run));
  job.Run();
  EXPECT_TRUE(did_run);
}

TEST_F(ItemParallelJobTest, FinishAllItems) {
  const int kItems = 111;
  bool was_processed[kItems];
  for (int i = 0; i < kItems; i++) {
    was_processed[i] = false;
  }
  ItemParallelJob job(i_isolate()->cancelable_task_manager(),
                      parallel_job_semaphore());
  job.AddTask(new EagerTask(i_isolate()));
  for (int i = 0; i < kItems; i++) {
    job.AddItem(new SimpleItem(&was_processed[i]));
  }
  job.Run();
  for (int i = 0; i < kItems; i++) {
    EXPECT_TRUE(was_processed[i]);
  }
}

TEST_F(ItemParallelJobTest, DistributeItems) {
  const int kItems = 73;
  bool was_processed[kItems];
  for (int i = 0; i < kItems; i++) {
    was_processed[i] = false;
  }
  ItemParallelJob job(i_isolate()->cancelable_task_manager(),
                      parallel_job_semaphore());
  for (int i = 0; i < kItems; i++) {
    job.AddItem(new SimpleItem(&was_processed[i]));
    job.AddTask(new TaskProcessingOneItem(i_isolate()));
  }
  job.Run();
  for (int i = 0; i < kItems; i++) {
    EXPECT_TRUE(was_processed[i]);
  }
}

}  // namespace internal
}  // namespace v8
