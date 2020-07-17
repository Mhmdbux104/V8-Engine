// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGING_METRICS_H_
#define V8_LOGGING_METRICS_H_

#include <memory>
#include <queue>

#include "include/v8-metrics.h"
#include "include/v8-platform.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/init/v8.h"

namespace v8 {
namespace internal {
namespace metrics {

class Recorder : public std::enable_shared_from_this<Recorder> {
 public:
  explicit Recorder(Isolate* isolate)
      : foreground_task_runner_(
            V8::GetCurrentPlatform()->GetForegroundTaskRunner(
                reinterpret_cast<v8::Isolate*>(isolate))) {}
  ~Recorder() { SetRecorder(nullptr); }

  void SetRecorder(
      const std::shared_ptr<v8::metrics::Recorder>& embedder_recorder) {
    base::MutexGuard lock_scope(&lock_);
    if (embedder_recorder_) {
      embedder_recorder_->NotifyIsolateDisposal();
    }
    std::atomic_store(&embedder_recorder_, embedder_recorder);
  }

  template <class T>
  void AddMainThreadEvent(const T& event, v8::Context::Token token) {
    std::shared_ptr<v8::metrics::Recorder> embedder_recorder =
        std::atomic_load(&embedder_recorder_);
    if (embedder_recorder) embedder_recorder->AddMainThreadEvent(event, token);
  }

  template <class T>
  void DelayMainThreadEvent(const T& event, v8::Context::Token token) {
    std::shared_ptr<v8::metrics::Recorder> embedder_recorder =
        std::atomic_load(&embedder_recorder_);
    if (!embedder_recorder_) return;
    base::MutexGuard lock_scope(&lock_);
    bool was_empty = delayed_events_.empty();
    delayed_events_.push(std::make_unique<DelayedEvent<T>>(event, token));
    if (was_empty) {
      foreground_task_runner_->PostDelayedTask(
          std::make_unique<Task>(shared_from_this()), 1.0);
    }
  }

  template <class T>
  void AddThreadSafeEvent(const T& event) {
    std::shared_ptr<v8::metrics::Recorder> embedder_recorder =
        std::atomic_load(&embedder_recorder_);
    if (embedder_recorder) embedder_recorder->AddThreadSafeEvent(event);
  }

 private:
  class DelayedEventBase {
   public:
    virtual ~DelayedEventBase() = default;

    virtual void Run(const std::shared_ptr<Recorder>& recorder) = 0;
  };

  template <class T>
  class DelayedEvent : public DelayedEventBase {
   public:
    DelayedEvent(const T& event, v8::Context::Token token)
        : event_(event), token_(token) {}

    void Run(const std::shared_ptr<Recorder>& recorder) override {
      recorder->AddMainThreadEvent(event_, token_);
    }

   protected:
    T event_;
    v8::Context::Token token_;
  };

  class Task : public v8::Task {
   public:
    explicit Task(const std::shared_ptr<Recorder>& recorder)
        : recorder_(recorder) {}

    void Run() override {
      std::queue<std::unique_ptr<Recorder::DelayedEventBase>> delayed_events;
      {
        base::MutexGuard lock_scope(&recorder_->lock_);
        delayed_events.swap(recorder_->delayed_events_);
      }
      while (!delayed_events.empty()) {
        delayed_events.front()->Run(recorder_);
        delayed_events.pop();
      }
    }

   private:
    std::shared_ptr<Recorder> recorder_;
  };

  void Delay(std::unique_ptr<Recorder::DelayedEventBase>&& event) {}

  base::Mutex lock_;
  std::shared_ptr<v8::TaskRunner> foreground_task_runner_;
  std::shared_ptr<v8::metrics::Recorder> embedder_recorder_;
  std::queue<std::unique_ptr<DelayedEventBase>> delayed_events_;
};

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
