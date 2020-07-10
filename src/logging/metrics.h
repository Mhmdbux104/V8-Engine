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

template <class T>
class Event : public T {
 public:
  explicit Event(Isolate* isolate, v8::Context::Token token)
      : recorder_(isolate->thread_safe_metrics_recorder()),
        token_(recorder_.operator bool() ? token
                                         : v8::Context::Token::Empty()) {}
  virtual ~Event() { Submit(); }

  virtual void Submit() {
    if (recorder_) {
      recorder_->Add(*this, token_);
    }
    recorder_.reset();
  }

  bool HasRecorder() const { return recorder_.operator bool(); }
  bool HasEmptyToken() const { return token_.IsEmpty(); }

 private:
  std::shared_ptr<v8::metrics::Recorder> recorder_;
  v8::Context::Token token_;
};

template <class T, int64_t T::*time,
          int64_t (base::TimeDelta::*precision)() const =
              &base::TimeDelta::InMicroseconds>
class TimedEvent : public Event<T> {
 public:
  explicit TimedEvent(Isolate* isolate, v8::Context::Token token)
      : Event<T>(isolate, token), start_time_(base::TimeTicks::Now()) {}

  void Submit() override {
    base::TimeDelta duration = base::TimeTicks::Now() - start_time_;
    this->*time = (duration.*precision)();
    Event<T>::Submit();
  }

 private:
  base::TimeTicks start_time_;
};

}  // namespace metrics
}  // namespace internal
}  // namespace v8

#endif  // V8_LOGGING_METRICS_H_
