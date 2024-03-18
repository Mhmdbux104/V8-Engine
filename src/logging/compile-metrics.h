// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGING_COMPILE_METRICS_H_
#define V8_LOGGING_COMPILE_METRICS_H_

#include "src/base/platform/elapsed-timer.h"

namespace v8::internal::metrics {

// See v8::Script::GetCompileMetrics.

enum class CompileMetric {
  kForegroundParseScriptMicroseconds,
  kBackgroundParseScriptMicroseconds,
  kBackgroundParseScriptExcludingWaitingMicroseconds,
  kForegroundCompileScriptInterpreterMicroseconds,
  kBackgroundCompileScriptInterpreterMicroseconds,
  kForegroundCreateCodeCacheMicroseconds,
  kForegroundDeserializeScriptMicroseconds,
  kBackgroundDeserializeScriptMicroseconds,

  kForegroundParseLazyFunctionMicroseconds,
  kForegroundCompileLazyFunctionInterpreterMicroseconds,
  kMax = kForegroundCompileLazyFunctionInterpreterMicroseconds
};

// TODO(): Add compile metrics for higher optimization tiers.
// FIXME: evals, how do they work? Can we somehow count them in?
// FIXME: are we now counting deserialize in the compile timer?
// FIXME: code cache production?

inline void InitializeCompileMetrics(
    Handle<FixedArray> compile_metrics_handle) {
  DisallowGarbageCollection no_gc;
  Tagged<FixedArray> compile_metrics = *compile_metrics_handle;
  for (int i = 0; i <= static_cast<int>(CompileMetric::kMax); i++) {
    compile_metrics->set(i, Smi::zero());
  }
}

inline void AddCompileMetric(Tagged<NativeContext> context, CompileMetric metric,
                             int64_t time_in_microseconds) {
  //printf("Setting compile metric:\n");
  //context->Print();
  Tagged<FixedArray> compile_metrics = context->compile_metrics();
  int ix = static_cast<int>(metric);
  int old_time = Smi::cast(compile_metrics->get(ix)).value();
  // FIXME: assert no overflow
  compile_metrics->set(
      ix, Smi::FromInt(old_time + static_cast<int>(time_in_microseconds)));

}

inline void AddCompileMetric(Handle<NativeContext> context, CompileMetric metric,
                             int64_t time_in_microseconds) {
  DisallowGarbageCollection no_gc;
  AddCompileMetric(*context, metric, time_in_microseconds);
}

class CompileMetricsScope {
 public:
  CompileMetricsScope(Handle<NativeContext> context, CompileMetric metric)
      : context_(context), metric_(metric) {
    timer_.Start();
  }

  ~CompileMetricsScope() {
    AddCompileMetric(context_, metric_, timer_.Elapsed().InMicroseconds());
  }

 private:
  base::ElapsedTimer timer_;
  Handle<NativeContext> context_;
  CompileMetric metric_;
};

}  // namespace v8::internal::metrics

#endif  // V8_LOGGING_COMPILE_METRICS_H_
