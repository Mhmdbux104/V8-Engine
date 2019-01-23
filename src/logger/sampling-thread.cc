// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/logger/sampling-thread.h"

#include "src/base/platform/time.h"
#include "src/globals.h"
#include "src/libsampler/sampler.h"

namespace v8 {
namespace internal {

const int SamplingThread::kSamplingThreadStackSize = 64 * KB;

SamplingThread::SamplingThread(sampler::Sampler* sampler,
                               int interval_microseconds)
    : base::Thread(
          base::Thread::Options("SamplingThread", kSamplingThreadStackSize)),
      sampler_(sampler),
      interval_microseconds_(interval_microseconds) {}

void SamplingThread::Run() {
  while (sampler_->IsActive()) {
    sampler_->DoSample();
    base::OS::Sleep(base::TimeDelta::FromMicroseconds(interval_microseconds_));
  }
}

}  // namespace internal
}  // namespace v8
