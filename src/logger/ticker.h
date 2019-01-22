// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TICKER_H_
#define V8_TICKER_H_

#include <memory>

#include "src/libsampler/sampler.h"
// TODO(petermarshall): Remove the includes below (SamplingThread)
#include "src/base/platform/platform.h"
#include "src/base/platform/time.h"
#include "src/globals.h"

namespace v8 {

namespace base {
class Thread;
}

namespace internal {

class Isolate;
class Profiler;

class SamplingThread : public base::Thread {
 public:
  static const int kSamplingThreadStackSize = 64 * KB;

  SamplingThread(sampler::Sampler* sampler, int interval_microseconds)
      : base::Thread(
            base::Thread::Options("SamplingThread", kSamplingThreadStackSize)),
        sampler_(sampler),
        interval_microseconds_(interval_microseconds) {}
  void Run() override {
    while (sampler_->IsActive()) {
      sampler_->DoSample();
      base::OS::Sleep(
          base::TimeDelta::FromMicroseconds(interval_microseconds_));
    }
  }

 private:
  sampler::Sampler* sampler_;
  const int interval_microseconds_;
};

class Ticker : public sampler::Sampler {
 public:
  Ticker(Isolate* isolate, int interval_microseconds);

  ~Ticker() override;

  void SetProfiler(Profiler* profiler);

  void ClearProfiler();

  void SampleStack(const v8::RegisterState& state) override;

 private:
  Profiler* profiler_ = nullptr;
  std::unique_ptr<SamplingThread> sampling_thread_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_TICKER_H_
