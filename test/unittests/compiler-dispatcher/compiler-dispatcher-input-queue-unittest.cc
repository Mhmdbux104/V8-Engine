// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/api/api.h"
#include "src/codegen/compiler.h"
#include "src/compiler-dispatcher/optimizing-compile-dispatcher.h"
#include "src/execution/isolate.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace internal {

class DummyCompilationJob : public TurbofanCompilationJob {
 public:
  explicit DummyCompilationJob(Isolate* isolate)
      : TurbofanCompilationJob(isolate, nullptr, State::kReadyToExecute) {}
  ~DummyCompilationJob() override = default;
  DummyCompilationJob(const DummyCompilationJob&) = delete;
  DummyCompilationJob& operator=(const DummyCompilationJob&) = delete;

  // OptimiziedCompilationJob implementation.
  Status PrepareJobImpl(Isolate* isolate) override { UNREACHABLE(); }

  Status ExecuteJobImpl(RuntimeCallStats* stats,
                        LocalIsolate* local_isolate) override {
    UNREACHABLE();
  }

  Status FinalizeJobImpl(Isolate* isolate) override { UNREACHABLE(); }

  void Dispose() override {
    // Override method to avoid call to Compiler::DisposeTurbofanCompilationJob.
  }
};

using OptimizingCompileInputQueueTest = TestWithPlatform;

Isolate* NewIsolate() {
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());
  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  v8::Isolate* isolate = v8::Isolate::New(create_params);
  return reinterpret_cast<Isolate*>(isolate);
}

bool AddDummyJob(Isolate* isolate, OptimizingCompileInputQueue& input_queue) {
  std::unique_ptr<TurbofanCompilationJob> job =
      std::make_unique<DummyCompilationJob>(isolate);
  return input_queue.Enqueue(job);
}

Isolate* Dequeue(OptimizingCompileInputQueue& input_queue) {
  if (TurbofanCompilationJob* job = input_queue.DequeueForTesting()) {
    Isolate* isolate = job->isolate();
    delete job;
    return isolate;
  }

  return nullptr;
}

TEST_F(OptimizingCompileInputQueueTest, HasJobForIsolate) {
  Isolate* isolate1 = NewIsolate();
  Isolate* isolate2 = NewIsolate();

  const int kQueueLength = 8;
  OptimizingCompileInputQueue queue(kQueueLength);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(!queue.HasJobForIsolate(isolate2));

  CHECK(AddDummyJob(isolate1, queue));
  CHECK(queue.HasJobForIsolate(isolate1));
  CHECK(!queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 1);

  CHECK(AddDummyJob(isolate2, queue));
  CHECK(queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 2);

  for (int i = 0; i < 6; i++) CHECK(AddDummyJob(isolate2, queue));
  CHECK(queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), kQueueLength);

  // Pop single job for isolate1
  CHECK_EQ(Dequeue(queue), isolate1);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 7);

  // Pop one job for isolate2
  CHECK_EQ(Dequeue(queue), isolate2);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 6);

  CHECK(AddDummyJob(isolate1, queue));
  CHECK(queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 7);

  for (int i = 0; i < 7; i++) CHECK_NOT_NULL(Dequeue(queue));
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(!queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 0);

  Isolate::Delete(isolate2);
  Isolate::Delete(isolate1);
}

TEST_F(OptimizingCompileInputQueueTest, FlushJobsForIsolate) {
  Isolate* isolate1 = NewIsolate();
  Isolate* isolate2 = NewIsolate();

  const int kQueueLength = 8;
  OptimizingCompileInputQueue queue(kQueueLength);
  CHECK(AddDummyJob(isolate1, queue));
  CHECK(AddDummyJob(isolate2, queue));
  CHECK_EQ(Dequeue(queue), isolate1);
  CHECK_EQ(Dequeue(queue), isolate2);

  for (int i = 0; i < 4; i++) {
    CHECK(AddDummyJob(isolate1, queue));
    CHECK(AddDummyJob(isolate2, queue));
  }

  CHECK(queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 8);

  queue.FlushJobsForIsolate(isolate1);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 4);

  queue.FlushJobsForIsolate(isolate1);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 4);

  queue.FlushJobsForIsolate(isolate2);
  CHECK(!queue.HasJobForIsolate(isolate1));
  CHECK(!queue.HasJobForIsolate(isolate2));
  CHECK_EQ(queue.Length(), 0);

  Isolate::Delete(isolate2);
  Isolate::Delete(isolate1);
}

}  // namespace internal
}  // namespace v8
