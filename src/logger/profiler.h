// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGER_PROFILER_H_
#define V8_LOGGER_PROFILER_H_

#include "include/v8-profiler.h"
#include "src/base/atomicops.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/semaphore.h"

namespace v8 {
namespace internal {

class Isolate;

// The Profiler samples pc and sp values for the main thread.
// Each sample is appended to a circular buffer.
// An independent thread removes data and writes it to the log.
// This design minimizes the time spent in the sampler.
//
class Profiler : public base::Thread {
 public:
  explicit Profiler(Isolate* isolate);
  void Engage();
  void Disengage();

  // Inserts collected profiling data into buffer.
  void Insert(v8::TickSample* sample);

  void Run() override;

 private:
  // Waits for a signal and removes profiling data.
  bool Remove(v8::TickSample* sample);

  // Returns the next index in the cyclic buffer.
  int Succ(int index);

  Isolate* isolate_;
  // Cyclic buffer for communicating profiling samples
  // between the signal handler and the worker thread.
  static const int kBufferSize = 128;
  v8::TickSample buffer_[kBufferSize];  // Buffer storage.
  int head_;                            // Index to the buffer head.
  base::Atomic32 tail_;                 // Index to the buffer tail.
  bool overflow_;  // Tell whether a buffer overflow has occurred.
  // Semaphore used for buffer synchronization.
  base::Semaphore buffer_semaphore_;

  // Tells whether worker thread should continue running.
  base::Atomic32 running_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_LOGGER_PROFILER_H_
