// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGING_METRICS_H_
#define V8_LOGGING_METRICS_H_

#include "include/v8-metrics.h"
#include "src/base/platform/time.h"
#include "src/execution/isolate.h"

namespace v8 {
namespace internal {
namespace metrics {

template <class T, int64_t (base::TimeDelta::*precision)() const =
                       &base::TimeDelta::InMicroseconds>
class TimedScope {
 public:
  TimedScope(T* event, int64_t T::*time)
      : event_(event), time_(time), start_time_(base::TimeTicks::Now()) {}
  ~TimedScope() {
    base::TimeDelta duration = base::TimeTicks::Now() - start_time_;
    event_->*time_ = (duration.*precision)();
  }

 private:
  T* event_;
  int64_t T::*time_;
  base::TimeTicks start_time_;
};

}  // namespace metrics
}  // namespace internal
}  // namespace v8

#endif  // V8_LOGGING_METRICS_H_
