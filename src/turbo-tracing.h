// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TURBO_TRACING_H_
#define V8_TURBO_TRACING_H_

#include "src/globals.h"
#include "src/vector.h"

namespace v8 {
namespace internal {

class Isolate;
class SharedFunctionInfo;

class TurboTracing {
 public:
  TurboTracing()
      : enabled_(false), graph_text_(false), graph_text_scheduled_(false) {}
  explicit TurboTracing(Handle<SharedFunctionInfo> shared);
  explicit TurboTracing(Vector<const char> debug_name);

  bool enabled() const { return enabled_; }
  bool graph_text() const { return graph_text_; }
  bool graph_text_scheduled() const { return graph_text_; }

 private:
  bool enabled_;
  bool graph_text_;
  bool graph_text_scheduled_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_TURBO_TRACING_H_
