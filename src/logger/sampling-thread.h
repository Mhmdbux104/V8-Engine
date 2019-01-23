// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGER_SAMPLING_THREAD_H_
#define V8_LOGGER_SAMPLING_THREAD_H_

#include "src/base/platform/platform.h"

namespace v8 {

namespace sampler {
class Sampler;
}

namespace internal {

class SamplingThread : public base::Thread {
 public:
  SamplingThread(sampler::Sampler* sampler, int interval_microseconds);

  void Run() override;

 private:
  static const int kSamplingThreadStackSize;

  sampler::Sampler* sampler_;
  const int interval_microseconds_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_LOGGER_SAMPLING_THREAD_H_
