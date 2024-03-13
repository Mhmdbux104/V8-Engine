// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LOGGING_COMPILE_METRICS_H_
#define V8_LOGGING_COMPILE_METRICS_H_

/*#include <memory>
#include <queue>

#include "include/v8-metrics.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"
#include "src/init/v8.h"
*/

#include "src/base/platform/elapsed-timer.h"

namespace v8 {

//class TaskRunner;

namespace internal {
namespace metrics {

// See v8::Script::GetCompileMetrics.

enum class CompileMetric {
  kForegroundParseScriptMicroseconds,
  kBackgroundParseScriptMicroseconds,
  kBackgroundParseScriptExcludingWaitingMicroseconds,
  kForegroundCompileScriptMicroseconds,
  kBackgroundCompileScriptMicroseconds,
  kForegroundCreateCodeCacheMicroseconds,
  kForegroundDeserializeScriptMicroseconds,

  // Metrics for lazy functions:
  kForegroundParseFunctionMicroseconds,
  kForegroundCompileFunctionMicroseconds,
  kMax = kForegroundCompileFunctionMicroseconds
};

class CompileMetricsScope {
public:
  CompileMetricsScope(Handle<Script> script, CompileMetric metric) :
  script_(script), metric_(static_cast<int>(metric)) {
    timer_.Start();
  }
  ~CompileMetricsScope() {
    int microseconds = static_cast<int>(timer_.Elapsed().InMicroseconds());
    DisallowGarbageCollection no_gc;
    Tagged<FixedArray> compile_metrics = script_->compile_metrics();
    int old_value = Smi::cast(compile_metrics->get(metric_)).value();
    compile_metrics->set(metric_, Smi::FromInt(old_value + microseconds));
  }

  // FIXME: pause and unpause
  private:
  Handle<Script> script_;
  int metric_;
  base::ElapsedTimer timer_;
};


}  // namespace metrics
}  // namespace internal
}  // namespace v8

#endif  // V8_LOGGING_COMPILE_METRICS_H_
