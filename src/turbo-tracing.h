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
  TurboTracing() : json_(false), text_(false), text_scheduled_(false) {}
  explicit TurboTracing(Handle<SharedFunctionInfo> shared);
  explicit TurboTracing(Vector<const char> debug_name);

  bool json() const { return json_; }
  bool text() const { return text_; }
  bool text_scheduled() const { return text_scheduled_; }

 private:
  bool json_;
  bool text_;
  bool text_scheduled_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_TURBO_TRACING_H_
