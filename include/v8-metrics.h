// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_METRICS_H_
#define V8_METRICS_H_

#include "v8.h"  // NOLINT(build/include_directory)

namespace v8 {
namespace metrics {

struct WasmModuleDecoded {
  bool async = false;
  bool streamed = false;
  bool success = false;
  size_t module_size_in_bytes = 0;
  size_t function_count = 0;
  int64_t wall_clock_time_in_us = 0;
};

struct WasmModuleCompiled {
  bool async = false;
  bool streamed = false;
  bool cached = false;
  bool deserialized = false;
  bool lazy = false;
  bool success = false;
  size_t code_size_in_bytes = 0;
  size_t liftoff_bailout_count = 0;
  int64_t wall_clock_time_in_us = 0;
};

struct WasmModuleInstantiated {
  bool async = false;
  bool success = false;
  size_t imported_function_count = 0;
  int64_t wall_clock_time_in_us = 0;
};

struct WasmModuleTieredUp {
  bool lazy = false;
  size_t code_size_in_bytes = 0;
  int64_t wall_clock_time_in_us = 0;
};

#define V8_METRICS_EVENTS(V) \
  V(WasmModuleDecoded)       \
  V(WasmModuleCompiled)      \
  V(WasmModuleInstantiated)  \
  V(WasmModuleTieredUp)

class Recorder {
 public:
#define DEFAULT_ADD_EVENT(E) \
  virtual void Add(const E& event, v8::Context::Token token) {}
  V8_METRICS_EVENTS(DEFAULT_ADD_EVENT)
#undef DEFAULT_ADD_EVENT

  virtual void NotifyIsolateDisposal() {}
  virtual ~Recorder() = default;
};

}  // namespace metrics
}  // namespace v8

#endif  // V8_METRICS_H_
