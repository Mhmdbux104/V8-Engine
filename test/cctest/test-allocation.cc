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

// Sanitizer allocations aren't configured to return nullptr, so skip all of
// these tests.
#if !defined(V8_USE_ADDRESS_SANITIZER) && !defined(MEMORY_SANITIZER) && \
    !defined(THREAD_SANITIZER)

namespace {

// Memory manager for testing that OOM callback is called. Its method
// implementations always fail.
class FailingMemoryManager : public v8::MemoryManager {
 public:
  FailingMemoryManager() { current_manager = this; }

  size_t AllocatePageSize() override {
    return v8::base::OS::AllocateAlignment();
  }

  size_t CommitPageSize() override { return v8::base::OS::CommitPageSize(); }

  void* GetRandomMmapAddr() override {
    return v8::base::OS::GetRandomMmapAddr();
  }

  void* Alloc(void* address, size_t length, size_t alignment,
              Permissions permissions) override {
    return nullptr;
  }

  void Free(void* address, size_t length) override {}

  bool SetPermissions(void* address, size_t length,
                      Permissions permissions) override {
    return false;
  }

  bool Decommit(void* address, size_t length) override { return false; }

  bool Recommit(void* address, size_t length,
                Permissions permissions) override {
    return false;
  }

  bool HasLazyCommits() override { return false; }

  void OnCriticalMemoryPressure() override { oom_callback_called = true; }

  static FailingMemoryManager* current_manager;
  bool oom_callback_called = false;
};

FailingMemoryManager* FailingMemoryManager::current_manager = nullptr;

bool DidCallOnCriticalMemoryPressure() {
  return FailingMemoryManager::current_manager &&
         FailingMemoryManager::current_manager->oom_callback_called;
}

// Implementation of v8::Platform that can register OOM callbacks.
class FailingPlatform : public TestPlatform {
 public:
  FailingPlatform() {
    // Query the current platform to generate random addresses before we become
    // the current platform.
    if (!huge_memory_size) {
      // No OS should be able to malloc/new this number of bytes. Generate
      // enough random values in the address space to get a very large fraction
      // of it. Using even larger values may trigger overflow from rounding or
      // padding, causing the allocations to succeed somehow.
      for (int i = 0; i < 100; i++) {
        huge_memory_size |= bit_cast<size_t>(manager.GetRandomMmapAddr());
      }
      // Make it larger than the available address space.
      huge_memory_size *= 2;
      CHECK_NE(0, huge_memory_size);
    }

    // Now that it's completely constructed, make this the current platform.
    i::V8::SetPlatformForTesting(this);
  }

  ~FailingPlatform() = default;

  v8::MemoryManager* GetMemoryManager() override { return &manager; }

  static uintptr_t huge_memory_size;
  FailingMemoryManager manager;
};

uintptr_t FailingPlatform::huge_memory_size = 0ULL;

void OnMallocedOperatorNewOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOnCriticalMemoryPressure())
    exit(strcmp(location, "Malloced operator new"));
  exit(1);
}

void OnNewArrayOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOnCriticalMemoryPressure()) exit(strcmp(location, "NewArray"));
  exit(1);
}

void OnAlignedAllocOOM(const char* location, const char* message) {
  // exit(0) if the OOM callback was called and location matches expectation.
  if (DidCallOnCriticalMemoryPressure()) exit(strcmp(location, "AlignedAlloc"));
  exit(1);
}

}  // namespace

TEST(AccountingAllocatorOOM) {
  FailingPlatform platform;
  v8::internal::AccountingAllocator allocator;
  CHECK(!platform.manager.oom_callback_called);
  v8::internal::Segment* result =
      allocator.GetSegment(FailingPlatform::huge_memory_size);
  // On a few systems, allocation somehow succeeds.
  CHECK_EQ(result == nullptr, platform.manager.oom_callback_called);
}

TEST(MallocedOperatorNewOOM) {
  FailingPlatform platform;
  CHECK(!platform.manager.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnMallocedOperatorNewOOM);
  // On failure, this won't return, since a Malloced::New failure is fatal.
  // In that case, behavior is checked in OnMallocedOperatorNewOOM before exit.
  void* result = v8::internal::Malloced::New(FailingPlatform::huge_memory_size);
  // On a few systems, allocation somehow succeeds.
  CHECK_EQ(result == nullptr, platform.manager.oom_callback_called);
}

TEST(NewArrayOOM) {
  FailingPlatform platform;
  CHECK(!platform.manager.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnNewArrayOOM);
  // On failure, this won't return, since a NewArray failure is fatal.
  // In that case, behavior is checked in OnNewArrayOOM before exit.
  int8_t* result =
      v8::internal::NewArray<int8_t>(FailingPlatform::huge_memory_size);
  // On a few systems, allocation somehow succeeds.
  CHECK_EQ(result == nullptr, platform.manager.oom_callback_called);
}

TEST(AlignedAllocOOM) {
  FailingPlatform platform;
  CHECK(!platform.manager.oom_callback_called);
  CcTest::isolate()->SetFatalErrorHandler(OnAlignedAllocOOM);
  // On failure, this won't return, since an AlignedAlloc failure is fatal.
  // In that case, behavior is checked in OnAlignedAllocOOM before exit.
  void* result = v8::internal::AlignedAlloc(FailingPlatform::huge_memory_size,
                                            v8::base::OS::AllocateAlignment());
  // On a few systems, allocation somehow succeeds.
  CHECK_EQ(result == nullptr, platform.manager.oom_callback_called);
}

TEST(AllocVirtualMemoryOOM) {
  FailingPlatform platform;
  CHECK(!platform.manager.oom_callback_called);
  v8::internal::VirtualMemory result;
  bool success = v8::internal::AllocVirtualMemory(
      FailingPlatform::huge_memory_size, nullptr, &result);
  // VirtualMemory uses FailingMemoryManager, which always fails to allocate.
  CHECK(!success);
  CHECK(!result.IsReserved());
  CHECK(platform.manager.oom_callback_called);
}

TEST(AlignedAllocVirtualMemoryOOM) {
  FailingPlatform platform;
  CHECK(!platform.manager.oom_callback_called);
  v8::internal::VirtualMemory result;
  bool success = v8::internal::AlignedAllocVirtualMemory(
      FailingPlatform::huge_memory_size, v8::base::OS::AllocateAlignment(),
      nullptr, &result);
  // VirtualMemory uses FailingMemoryManager, which always fails to allocate.
  CHECK(!success);
  CHECK(!result.IsReserved());
  CHECK(platform.manager.oom_callback_called);
}

#endif  // !defined(V8_USE_ADDRESS_SANITIZER) && !defined(MEMORY_SANITIZER) &&
        // !defined(THREAD_SANITIZER)
