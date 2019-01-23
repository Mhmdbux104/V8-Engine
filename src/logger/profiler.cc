// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/logger/profiler.h"

// #include "src/isolate.h"

namespace v8 {
namespace internal {

Profiler::Profiler(Isolate* isolate)
    : base::Thread(Options("v8:Profiler")),
      isolate_(isolate),
      head_(0),
      overflow_(false),
      buffer_semaphore_(0) {
  base::Relaxed_Store(&tail_, 0);
  base::Relaxed_Store(&running_, 0);
}

void Profiler::Engage() {
  std::vector<base::OS::SharedLibraryAddress> addresses =
      base::OS::GetSharedLibraryAddresses();
  USE(isolate_);
  // TODO(petermarshall): uncomment
  // for (const auto& address : addresses) {
  //   LOG(isolate_, SharedLibraryEvent(address.library_path, address.start,
  //                                    address.end, address.aslr_slide));
  // }

  // Start thread processing the profiler buffer.
  base::Relaxed_Store(&running_, 1);
  Start();

  // Register to get ticks.
  // TODO(petermarshall): bigass dependency chain here
  // Logger* logger = isolate_->logger();
  // logger->ticker_->SetProfiler(this);

  // logger->ProfilerBeginEvent();
}

void Profiler::Disengage() {
  // Stop receiving ticks.
  // TODO(petermarshall): bigass dependency chain here
  // isolate_->logger()->ticker_->ClearProfiler();

  // Terminate the worker thread by setting running_ to false,
  // inserting a fake element in the queue and then wait for
  // the thread to terminate.
  base::Relaxed_Store(&running_, 0);
  v8::TickSample sample;
  Insert(&sample);
  Join();

  // TODO(petermarshall): uncomment
  // LOG(isolate_, UncheckedStringEvent("profiler", "end"));
}

// Inserts collected profiling data into buffer.
void Profiler::Insert(v8::TickSample* sample) {
  if (Succ(head_) == static_cast<int>(base::Relaxed_Load(&tail_))) {
    overflow_ = true;
  } else {
    buffer_[head_] = *sample;
    head_ = Succ(head_);
    buffer_semaphore_.Signal();  // Tell we have an element.
  }
}

void Profiler::Run() {
  v8::TickSample sample;
  bool overflow = Remove(&sample);
  while (base::Relaxed_Load(&running_)) {
    // TODO(petermarshall): uncomment
    //   LOG(isolate_, TickEvent(&sample, overflow));
    overflow = Remove(&sample);
  }
}

// Waits for a signal and removes profiling data.
bool Profiler::Remove(v8::TickSample* sample) {
  buffer_semaphore_.Wait();  // Wait for an element.
  *sample = buffer_[base::Relaxed_Load(&tail_)];
  bool result = overflow_;
  base::Relaxed_Store(
      &tail_, static_cast<base::Atomic32>(Succ(base::Relaxed_Load(&tail_))));
  overflow_ = false;
  return result;
}

// Returns the next index in the cyclic buffer.
int Profiler::Succ(int index) { return (index + 1) % kBufferSize; }

}  // namespace internal
}  // namespace v8
