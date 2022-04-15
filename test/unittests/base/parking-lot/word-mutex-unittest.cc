// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/parking-lot/word-mutex.h"

#include <memory>
#include <vector>

#include "src/base/platform/mutex.h"  // For LockGuard
#include "src/base/platform/platform.h"
#include "src/base/platform/semaphore.h"
#include "src/base/platform/time.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace base {
namespace parking_lot {

TEST(WordMutex, LockGuardWordMutex) {
  WordMutex mutex;
  { LockGuard<WordMutex> lock_guard(&mutex); }
  { LockGuard<WordMutex> lock_guard(&mutex); }
}

TEST(WordMutex, MultipleWordMutexes) {
  WordMutex mutex1;
  WordMutex mutex2;
  WordMutex mutex3;
  // Order 1
  mutex1.Lock();
  mutex2.Lock();
  mutex3.Lock();
  mutex1.Unlock();
  mutex2.Unlock();
  mutex3.Unlock();
  // Order 2
  mutex1.Lock();
  mutex2.Lock();
  mutex3.Lock();
  mutex3.Unlock();
  mutex2.Unlock();
  mutex1.Unlock();
}

TEST(WordMutex, TryLock) {
  WordMutex mutex;
  EXPECT_TRUE(mutex.TryLock());
  mutex.Unlock();
}

TEST(WordMutex, ExternalStorage) {
  std::atomic<uintptr_t> storage{0};
  WordMutex* mutex = WordMutex::FromExternalStorage(&storage);
  mutex->Lock();
  mutex->Unlock();
}

namespace {

class LockingThread final : public Thread {
 public:
  LockingThread(WordMutex* mutex, Semaphore* sema_ready,
                Semaphore* sema_execute_start, Semaphore* sema_execute_complete)
      : Thread(Options("ThreadWithWordMutex")),
        mutex_(mutex),
        sema_ready_(sema_ready),
        sema_execute_start_(sema_execute_start),
        sema_execute_complete_(sema_execute_complete) {}

  void Run() override {
    sema_ready_->Signal();
    sema_execute_start_->Wait();
    DCHECK_NOT_NULL(mutex_);
    LockGuard<WordMutex> guard(mutex_);
    OS::Sleep(base::TimeDelta::FromMilliseconds(1));
    sema_execute_complete_->Signal();
  }

  WordMutex* mutex_;
  Semaphore* sema_ready_;
  Semaphore* sema_execute_start_;
  Semaphore* sema_execute_complete_;
};

}  // namespace

TEST(WordMutex, MultipleThreadsContention) {
  constexpr int kThreads = 128;

  WordMutex contended_mutex;
  Semaphore sema_ready(0);
  Semaphore sema_execute_start(0);
  Semaphore sema_execute_complete(0);
  std::vector<std::unique_ptr<LockingThread>> threads;
  for (int i = 0; i < kThreads; i++) {
    auto thread = std::make_unique<LockingThread>(&contended_mutex, &sema_ready,
                                                  &sema_execute_start,
                                                  &sema_execute_complete);
    CHECK(thread->Start());
    threads.push_back(std::move(thread));
  }

  for (int i = 0; i < kThreads; i++) sema_ready.Wait();
  for (int i = 0; i < kThreads; i++) sema_execute_start.Signal();
  for (int i = 0; i < kThreads; i++) sema_execute_complete.Wait();

  for (auto& thread : threads) {
    thread->Join();
  }

  EXPECT_FALSE(contended_mutex.IsHeld());
}

}  // namespace parking_lot
}  // namespace base
}  // namespace v8
