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

inline void AddCompileMetric(Handle<Script> script, CompileMetric metric_ix,
                             int64_t time_in_microseconds) {
  DisallowGarbageCollection no_gc;
  Tagged<FixedArray> compile_metrics = script->compile_metrics();
  int ix = static_cast<int>(metric_ix);
  int old_time = Smi::cast(compile_metrics->get(ix)).value();
  // FIXME: assert no overflow
  compile_metrics->set(
      ix, Smi::FromInt(old_time + static_cast<int>(time_in_microseconds)));
}

class CompileMetricsScope {
 public:
  CompileMetricsScope(Handle<Script> script, CompileMetric metric)
      : maybe_script_(script), metric_(metric) {
    timer_.Start();
  }

  CompileMetricsScope(CompileMetric metric) : metric_(metric) {
    timer_.Start();
  }

  // For cases where we don't yet have a Script object when starting the timer.
  void set_script(Handle<Script> script) { maybe_script_ = script; }

  ~CompileMetricsScope() {
    timer_.Stop();
    if (Handle<Script> script; maybe_script_.ToHandle(&script)) {
      AddCompileMetric(script, metric_, timer_.Elapsed().InMicroseconds());
    }
  }

 protected:
  base::ElapsedTimer timer_;
  MaybeHandle<Script> maybe_script_;

 private:
  CompileMetric metric_;
};

}  // namespace v8::internal::metrics

#endif  // V8_LOGGING_COMPILE_METRICS_H_
