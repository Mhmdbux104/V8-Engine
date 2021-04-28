// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/time.h"
#include "src/base/utils/random-number-generator.h"
#include "src/libsampler/sampler.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace sampler {

// There seem to be problems with reader-writer mutexes and signal handling on
// Mac, see https://crbug.com/v8/11399 and
// https://stackoverflow.com/questions/22643374/deadlock-with-pthread-rwlock-t-and-signals
// This test reproduces it, and can be used to test if this problem is fixed in
// future Mac releases.

#ifdef USE_SIGNALS

TEST(SamplingPlusSharedMutexes) {
  static constexpr int kNumMutexes = 1024;
  // 10us * 10000 = 100ms
  static constexpr auto kSleepBetweenSamples =
      base::TimeDelta::FromMicroseconds(10);
  static constexpr size_t kNumSamples = 10000;

  class TestSampler : public Sampler {
   public:
    explicit TestSampler(Isolate* isolate) : Sampler(isolate) {}

    void SampleStack(const v8::RegisterState&) override {
      // Noop.
    }
  };

  class TestSamplingThread : public base::Thread {
   public:
    explicit TestSamplingThread(Sampler* sampler,
                                std::atomic<size_t>* remaining_samples)
        : Thread(base::Thread::Options{"TestSamplingThread"}),
          sampler_(sampler),
          remaining_samples_(remaining_samples) {}

    void Run() override {
      DCHECK_NE(0, remaining_samples_->load(std::memory_order_relaxed));
      while (remaining_samples_->fetch_sub(1, std::memory_order_relaxed)) {
        sampler_->DoSample();
        base::OS::Sleep(kSleepBetweenSamples);
      }
      DCHECK_EQ(0, remaining_samples_->load(std::memory_order_relaxed));
    }

   private:
    Sampler* sampler_;
    std::atomic<size_t>* remaining_samples_;
  };

  class SharedMutexTestThread : public base::Thread {
   public:
    SharedMutexTestThread(base::SharedMutex* mutexes,
                          std::atomic<size_t>* remaining_samples,
                          int64_t rng_seed)
        : Thread(Thread::Options{"SharedMutexTestThread"}),
          mutexes_(mutexes),
          remaining_samples_(remaining_samples),
          rng_(rng_seed) {}

    void Run() override {
      while (remaining_samples_->load(std::memory_order_relaxed) > 0) {
        size_t idx = rng_.NextInt(kNumMutexes);
        base::SharedMutex* mutex = &mutexes_[idx];
        if (rng_.NextBool()) {
          mutex->LockShared();
          mutex->UnlockShared();
        } else {
          mutex->LockExclusive();
          mutex->UnlockExclusive();
        }
      }
    }

   private:
    base::SharedMutex* mutexes_;
    std::atomic<size_t>* remaining_samples_;
    base::RandomNumberGenerator rng_;
  };

  Isolate* isolate = CcTest::isolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  std::atomic<size_t> remaining_samples{kNumSamples};
  base::SharedMutex mutexes[kNumMutexes];

  TestSampler sampler(isolate);
  TestSamplingThread sampling_thread(&sampler, &remaining_samples);
  sampler.Start();
  sampling_thread.StartSynchronously();

  std::vector<std::unique_ptr<SharedMutexTestThread>> threads(10);
  for (auto& thread : threads) {
    thread = std::make_unique<SharedMutexTestThread>(
        mutexes, &remaining_samples,
        i_isolate->random_number_generator()->NextInt64());
    CHECK(thread->Start());
  }

  sampling_thread.Join();
  for (auto& thread : threads) thread->Join();
  sampler.Stop();
}

#endif  // USE_SIGNALS

}  // namespace sampler
}  // namespace v8
