// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGER_TICKER_H_
#define V8_LOGGER_TICKER_H_

#include <memory>

#include "src/libsampler/sampler.h"

namespace v8 {

namespace base {
class Thread;
}

namespace internal {

class Isolate;
class Profiler;
class SamplingThread;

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

#endif  // V8_LOGGER_TICKER_H_
