// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <fstream>

#include "src/isolate.h"
#include "src/objects/shared-function-info.h"
#include "src/turbo-tracing.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

TurboTracing::TurboTracing(Handle<SharedFunctionInfo> shared) : TurboTracing() {
  if (FLAG_trace_turbo || FLAG_trace_turbo_graph ||
      FLAG_trace_turbo_scheduled) {
    bool passes_filter = shared->PassesFilter(FLAG_trace_turbo_filter);
    enabled_ = FLAG_trace_turbo && passes_filter;
    graph_text_ = FLAG_trace_turbo_graph && passes_filter;
    graph_text_scheduled_ = FLAG_trace_turbo_scheduled && passes_filter;
  }
}

TurboTracing::TurboTracing(Vector<const char> debug_name) : TurboTracing() {
  if (FLAG_trace_turbo || FLAG_trace_turbo_graph ||
      FLAG_trace_turbo_scheduled) {
    bool passes_filter =
        PassesFilter(debug_name, CStrVector(FLAG_trace_turbo_filter));
    enabled_ = FLAG_trace_turbo && passes_filter;
    graph_text_ = FLAG_trace_turbo_graph && passes_filter;
    graph_text_scheduled_ = FLAG_trace_turbo_scheduled && passes_filter;
  }
}

}  // namespace internal
}  // namespace v8
