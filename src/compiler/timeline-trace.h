// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TIMELINE_TRACE_H_
#define V8_COMPILER_TIMELINE_TRACE_H_

#include <chrono>
#include <fstream>
#include <string>
#include <thread>

#define TIMELINE_TRACE_OUTPUT_FOLDER "tlt_concurrent/"

namespace v8 {
namespace internal {
namespace compiler {

class TimelineTrace {
  TimelineTrace(const std::string& function) {
    stream_.open(std::string(TIMELINE_TRACE_OUTPUT_FOLDER) + function + ".tlt",
                 std::ios::out | std::ios::trunc);
    start_ = std::chrono::high_resolution_clock::now();
    stream_ << "S;" << function << ";" << std::this_thread::get_id() << ";"
            << std::chrono::duration_cast<std::chrono::microseconds>(
                   start_.time_since_epoch())
                   .count()
            << "\n";
  }

 public:
  ~TimelineTrace() {
    if (stream_.is_open()) {
      stream_ << "H;;" << std::this_thread::get_id() << ";"
              << GetMicroSecondsPassed() << "\n";
      stream_.close();
    }
  }

  static std::unique_ptr<TimelineTrace> Start(const std::string& function) {
    return std::unique_ptr<TimelineTrace>(new TimelineTrace(function));
  }

  void BeginStep(const std::string& name) {
    if (stream_.is_open()) {
      stream_ << "B;" << name << ";" << std::this_thread::get_id() << ";"
              << GetMicroSecondsPassed() << "\n";
    }
  }

  void EndStep(const std::string& name) {
    if (stream_.is_open()) {
      stream_ << "E;" << name << ";" << std::this_thread::get_id() << ";"
              << GetMicroSecondsPassed() << "\n";
    }
  }

 private:
  int64_t GetMicroSecondsPassed() const {
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::high_resolution_clock::now() - start_)
        .count();
  }

 private:
  std::ofstream stream_;
  std::chrono::high_resolution_clock::time_point start_;
};

class TimelineTraceScope {
 public:
  TimelineTraceScope(TimelineTrace* trace, std::string name)
      : trace_(trace), name_(std::move(name)) {
    trace_->BeginStep(name_);
  }
  ~TimelineTraceScope() { trace_->EndStep(name_); }

 private:
  TimelineTrace* trace_;
  std::string name_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_TIMELINE_TRACE_H_
