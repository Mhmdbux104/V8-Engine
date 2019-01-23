// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/logger/ticker.h"

#include "include/v8-profiler.h"
#include "src/base/platform/platform.h"
#include "src/logger/profiler.h"
#include "src/logger/sampling-thread.h"

namespace v8 {
namespace internal {

Ticker::Ticker(Isolate* isolate, int interval_microseconds)
    : sampler::Sampler(reinterpret_cast<v8::Isolate*>(isolate)),
      sampling_thread_(
          base::make_unique<SamplingThread>(this, interval_microseconds)) {}

Ticker::~Ticker() {
  if (IsActive()) Stop();
}

void Ticker::SetProfiler(Profiler* profiler) {
  DCHECK_NULL(profiler_);
  profiler_ = profiler;
  if (!IsActive()) Start();
  sampling_thread_->StartSynchronously();
}

void Ticker::ClearProfiler() {
  profiler_ = nullptr;
  if (IsActive()) Stop();
  sampling_thread_->Join();
}

void Ticker::SampleStack(const v8::RegisterState& state) {
  if (!profiler_) return;
  TickSample sample;
  sample.Init(this->isolate(), state, TickSample::kIncludeCEntryFrame, true);
  profiler_->Insert(&sample);
}

}  // namespace internal
}  // namespace v8
