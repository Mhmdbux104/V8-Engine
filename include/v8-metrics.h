// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_METRICS_H_
#define V8_METRICS_H_

#include "v8.h" // NOLINT(build/include_directory)

namespace v8 {
namespace metrics {

// Event structs defined here.

#define V8_METRICS_EVENTS(V)  // Event structs listed here.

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
