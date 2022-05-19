// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/scoped-timer.h"

#include <cstdarg>

#include "src/execution/isolate.h"

namespace v8 {
namespace internal {
namespace tmp {

void ScopedTimerLogger::report() {
  bool first = true;
  for (const auto& [label, sample] : samples_) {
    if (sample.count == 0) continue;
    if (first) log("ScopedTimerLogger: {\"scope\": \"%s\"", name_);
    const double avg = sample.total.InMillisecondsF() / sample.count;
    log(", \"%s\": {\"count\": %d, \"max\": %lf, \"sum\": %lf, \"avg\": %lf}",
        label.c_str(), sample.count, sample.max.InMillisecondsF(),
        sample.total.InMillisecondsF(), avg);
    first = false;
  }
  if (!first) log("}\n");
  reset();
}

void ScopedTimerLogger::log(const char* format, ...) {
  va_list arguments;
  va_start(arguments, format);
  base::OS::VPrint(format, arguments);
  va_end(arguments);
}

void ScopedTimerLoggerWithIsolate::log(const char* format, ...) {
  if (newline_) isolate_->PrintWithTimestamp("");
  va_list arguments;
  va_start(arguments, format);
  base::OS::VPrint(format, arguments);
  va_end(arguments);
  newline_ = format[strlen(format) - 1] == '\n';
}

void ScopedTimerLoggerWithIsolateToFile::log(const char* format, ...) {
  FILE* fp = fopen(filename_, "a");
  if (fp == nullptr) {
    perror("ScopedTimerLoggerWithIsolateToFile, cannot append to log file");
    return;
  }
  if (newline_) {
    base::OS::FPrint(fp, "[%d:%p] %8.0f ms: ", base::OS::GetCurrentProcessId(),
                     static_cast<void*>(isolate_),
                     isolate_->time_millis_since_init());
  }
  va_list arguments;
  va_start(arguments, format);
  base::OS::VFPrint(fp, format, arguments);
  va_end(arguments);
  fclose(fp);
  newline_ = format[strlen(format) - 1] == '\n';
}

}  // namespace tmp
}  // namespace internal
}  // namespace v8
