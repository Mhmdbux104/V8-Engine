// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/embedder-sampling.h"

#include "include/v8.h"
#include "src/init/v8.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

class EmbedderSampler::Task final : public CancelableTask {
 public:
  explicit Task(EmbedderSampler* sampler)
      : CancelableTask(sampler->isolate()), sampler_(sampler) {}

  void RunInternal() final {
    printf("RUN %p\n", sampler_->isolate());
    for (auto& delegate : sampler_->delegates_) {
      delegate->GetEmbedderMemory();
    }
    sampler_->Schedule();
  }

 private:
  EmbedderSampler* sampler_;
};

EmbedderSampler::EmbedderSampler(Isolate* isolate, double sample_interval)
    : isolate_(isolate), sample_interval_(sample_interval) {
  printf("interval: %f\n", sample_interval_);
}

void EmbedderSampler::Start() {
  should_schedule_ = true;
  Schedule();
}

void EmbedderSampler::StopAfterNextInvocation() { should_schedule_ = false; }

void EmbedderSampler::Schedule() {
  if (!should_schedule_) return;
  auto* isolate = reinterpret_cast<v8::Isolate*>(isolate_);
  auto taskrunner = V8::GetCurrentPlatform()->GetForegroundTaskRunner(isolate);
  taskrunner->PostDelayedTask(std::make_unique<Task>(this), sample_interval_);
}

void EmbedderSampler::AddEmbedderMemberDelegate(
    std::unique_ptr<v8::EmbedderMemoryDelegate> delegate) {
  delegates_.push_back(std::move(delegate));
  if (!should_schedule_) Start();
}

}  // namespace internal
}  // namespace v8
