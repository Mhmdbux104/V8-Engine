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

// No machine should be able to allocate its entire address space.
static const size_t kImpossibleMalloc =
    1UL << (v8::internal::kPointerSize * v8::internal::kBitsPerByte - 4);

void OnMallocedOOM(const char* location, const char* message) {
  CHECK_NOT_NULL(MockAllocationPlatform::current_platform);
  CHECK(MockAllocationPlatform::current_platform->oom_callback_called);
  // Exit with 0 if the location matches our expectation.
  exit(strcmp(location, "Malloced operator new"));
}

void OnNewArrayOOM(const char* location, const char* message) {
  CHECK_NOT_NULL(MockAllocationPlatform::current_platform);
  CHECK(MockAllocationPlatform::current_platform->oom_callback_called);
  // Exit with 0 if the location matches our expectation.
  exit(strcmp(location, "NewArray"));
}

void OnAlignedAllocOOM(const char* location, const char* message) {
  CHECK_NOT_NULL(MockAllocationPlatform::current_platform);
  CHECK(MockAllocationPlatform::current_platform->oom_callback_called);
  // Exit with 0 if the location matches our expectation.
  exit(strcmp(location, "AlignedAlloc"));
}

}  // namespace

TEST(AccountingAllocatorOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  v8::internal::AccountingAllocator allocator;
  CHECK(!platform.oom_callback_called);
  CHECK_NULL(allocator.GetSegment(kImpossibleMalloc));
  CHECK(platform.oom_callback_called);

  i::V8::SetPlatformForTesting(old_platform);
}

TEST(MallocedOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnMallocedOOM);
  // This won't return, since a Malloced::New failure is a fatal error.
  // Behavior is checked in OnMallocedOOM before exit.
  v8::internal::Malloced::New(kImpossibleMalloc);
}

TEST(NewArrayOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnNewArrayOOM);
  // This won't return, since a NewArray failure is a fatal error.
  // Behavior is checked in OnNewArrayOOM before exit.
  v8::internal::NewArray<char>(kImpossibleMalloc);
}

TEST(AlignedAllocOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnAlignedAllocOOM);
  // This won't return, since a AlignedAlloc failure is a fatal error.
  // Behavior is checked in OnAlignedAllocOOM before exit.
  v8::internal::AlignedAlloc(kImpossibleMalloc,
                             v8::base::OS::AllocateAlignment());
}

TEST(AllocVirtualMemoryOOM) {
  v8::Platform* old_platform = i::V8::GetCurrentPlatform();
  MockAllocationPlatform platform(old_platform);
  i::V8::SetPlatformForTesting(&platform);

  CHECK(!platform.oom_callback_called);
  v8::base::VirtualMemory result;
  CHECK(!v8::internal::AllocVirtualMemory(kImpossibleMalloc, nullptr, &result));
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
      kImpossibleMalloc, v8::base::OS::AllocateAlignment(), nullptr, &result));
  CHECK(!result.IsReserved());
  CHECK(platform.oom_callback_called);

  i::V8::SetPlatformForTesting(old_platform);
}
