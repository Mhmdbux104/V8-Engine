// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_SCOPED_TIMER_H_
#define V8_UTILS_SCOPED_TIMER_H_

#include <map>
#include <set>
#include <string>

#include "include/v8-isolate.h"
#include "src/base/platform/elapsed-timer.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {
namespace tmp {

struct ScopedTimerSample {
  int count;
  base::TimeDelta total, max;
};

struct ScopedTimerInfo {
  std::map<std::string, ScopedTimerSample> samples_;
  void reset() { samples_.clear(); }
};

class ScopedTimer final {
 public:
  explicit ScopedTimer(ScopedTimerInfo* info)
      : labels_({"default"}), info_(info) {
    DCHECK_NOT_NULL(info_);
    timer_.Start();
  }

  ~ScopedTimer() {
    base::TimeDelta dt = timer_.Elapsed();
    for (const auto& label : labels_) {
      auto& sample = info_->samples_[label];
      ++sample.count;
      sample.total += dt;
      if (dt > sample.max) sample.max = dt;
    }
  }
  void addLabel(const std::string& label) { labels_.insert(label); }

 private:
  std::set<std::string> labels_;
  base::ElapsedTimer timer_;
  ScopedTimerInfo* info_;
};

class ScopedTimerLogger : public ScopedTimerInfo {
 public:
  explicit ScopedTimerLogger(const char* name) : name_(name) {}
  ~ScopedTimerLogger() { report(); }
  void report();

 protected:
  virtual void log(const char* format, ...);
  const char* name_;
};

class ScopedTimerLoggerWithIsolate : public ScopedTimerLogger {
 public:
  explicit ScopedTimerLoggerWithIsolate(const char* name, Isolate* isolate)
      : ScopedTimerLogger(name), isolate_(isolate), newline_(true) {
    DCHECK_NOT_NULL(isolate);
  }
  ~ScopedTimerLoggerWithIsolate() { report(); }

 protected:
  void log(const char* format, ...) override;
  Isolate* isolate_;
  bool newline_;
};

class ScopedTimerLoggerWithIsolateToFile : public ScopedTimerLoggerWithIsolate {
 public:
  explicit ScopedTimerLoggerWithIsolateToFile(const char* name,
                                              Isolate* isolate,
                                              const char* filename)
      : ScopedTimerLoggerWithIsolate(name, isolate), filename_(filename) {}
  ~ScopedTimerLoggerWithIsolateToFile() { report(); }

 protected:
  void log(const char* format, ...) override;
  const char* filename_;
};

}  // namespace tmp
}  // namespace internal
}  // namespace v8

#endif  // V8_UTILS_SCOPED_TIMER_H_
