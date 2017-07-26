// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include <stdlib.h>
#include <string.h>

#include "src/v8.h"

#include "test/cctest/cctest.h"

using v8::internal::AccountingAllocator;

using v8::IdleTask;
using v8::Isolate;
using v8::Task;

#include "src/allocation.h"
#include "src/zone/accounting-allocator.h"

namespace {

// Minimal implementation of platform that can receive OOM callbacks.
class MockAllocationPlatform : public v8::Platform {
 public:
  explicit MockAllocationPlatform(v8::Platform* platform) {
    current_platform = this;
  }
  virtual ~MockAllocationPlatform() {}

  void OutOfMemory() override { oom_callback_called = true; }

  void CallOnBackgroundThread(Task* task,
                              ExpectedRuntime expected_runtime) override {}

  void CallOnForegroundThread(Isolate* isolate, Task* task) override {}

  void CallDelayedOnForegroundThread(Isolate* isolate, Task* task,
                                     double delay_in_seconds) override {}

  double MonotonicallyIncreasingTime() override { return 0.0; }

  void CallIdleOnForegroundThread(Isolate* isolate, IdleTask* task) override {}

  bool IdleTasksEnabled(Isolate* isolate) override { return false; }

  v8::TracingController* GetTracingController() override {
    return &tracing_controller_;
  }

  bool PendingIdleTask() { return false; }

  void PerformIdleTask(double idle_time_in_seconds) {}

  bool PendingDelayedTask() { return false; }

  void PerformDelayedTask() {}

  static MockAllocationPlatform* current_platform;
  bool oom_callback_called = false;

 private:
  v8::TracingController tracing_controller_;

  DISALLOW_COPY_AND_ASSIGN(MockAllocationPlatform);
};

MockAllocationPlatform* MockAllocationPlatform::current_platform = nullptr;

bool DidCallOutOfMemory() {
  return MockAllocationPlatform::current_platform &&
         MockAllocationPlatform::current_platform->oom_callback_called;
}

// No OS should be able to malloc/new this amount. Generate enough random
// values in the address space to get a very large fraction of it. The problem
// with using even larger values is that overflow from rounding or padding can
// cause them to succeed, though for a smaller amount than the request.
size_t GetHugeMemoryAmount() {
  static size_t huge_memory = 0;
  if (!huge_memory) {
    for (int i = 0; i < 100; i++) {
      huge_memory |= bit_cast<size_t>(v8::base::OS::GetRandomMmapAddr());
    }
  }
  return huge_memory;
}

void OnMallocedOperatorNewOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOutOfMemory()) exit(strcmp(location, "Malloced operator new"));
  exit(1);
}

void OnNewArrayOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOutOfMemory()) exit(strcmp(location, "NewArray"));
  exit(1);
}

void OnAlignedAllocOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOutOfMemory()) exit(strcmp(location, "AlignedAlloc"));
  exit(1);
}

}  // namespace

TEST(AccountingAllocatorOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  v8::internal::AccountingAllocator allocator;
  CHECK(!platform.oom_callback_called);
  CHECK_NULL(allocator.GetSegment(GetHugeMemoryAmount()));
  CHECK(platform.oom_callback_called);

  i::V8::SetPlatformForTesting(old_platform);
}

TEST(MallocedOperatorNewOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnMallocedOperatorNewOOM);
  // This won't return, since a Malloced::New failure is a fatal error.
  // Behavior is checked in OnMallocedOOM before exit.
  USE(v8::internal::Malloced::New(GetHugeMemoryAmount()));
  UNREACHABLE();
}

TEST(NewArrayOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnNewArrayOOM);
  // This won't return, since a NewArray failure is a fatal error.
  // Behavior is checked in OnNewArrayOOM before exit.
  USE(v8::internal::NewArray<int8_t>(GetHugeMemoryAmount()));
  UNREACHABLE();
}

TEST(AlignedAllocOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnAlignedAllocOOM);
  // This won't return, since a AlignedAlloc failure is a fatal error.
  // Behavior is checked in OnAlignedAllocOOM before exit.
  USE(v8::internal::AlignedAlloc(GetHugeMemoryAmount(),
                                 v8::base::OS::AllocateAlignment()));
  UNREACHABLE();
}

TEST(AllocVirtualMemoryOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  v8::base::VirtualMemory result;
  CHECK(!v8::internal::AllocVirtualMemory(GetHugeMemoryAmount(), nullptr,
                                          &result));
  CHECK(!result.IsReserved());
  CHECK(platform.oom_callback_called);

  i::V8::SetPlatformForTesting(old_platform);
}

TEST(AlignedAllocVirtualMemoryOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  v8::base::VirtualMemory result;
  CHECK(!v8::internal::AlignedAllocVirtualMemory(
      GetHugeMemoryAmount(), v8::base::OS::AllocateAlignment(), nullptr,
      &result));
  CHECK(!result.IsReserved());
  CHECK(platform.oom_callback_called);

  i::V8::SetPlatformForTesting(old_platform);
}
