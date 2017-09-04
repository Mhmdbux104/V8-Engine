// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_RUNTIME_PROFILER_H_
#define V8_RUNTIME_PROFILER_H_

#include "src/allocation.h"

namespace v8 {
namespace internal {

class Isolate;
class JavaScriptFrame;
class JSFunction;
enum class OptimizationReason : uint8_t;

class RuntimeProfiler {
 public:
  explicit RuntimeProfiler(Isolate* isolate);

  void MarkCandidatesForOptimization();

  void NotifyICChanged() {}

  void AttemptOnStackReplacement(JavaScriptFrame* frame,
                                 int nesting_levels = 1);

 private:
  void MaybeOptimize(JSFunction* function, JavaScriptFrame* frame);
  // Potentially attempts OSR from and returns whether no other
  // optimization attempts should be made.
  bool MaybeOSR(JSFunction* function, JavaScriptFrame* frame);
  OptimizationReason ShouldOptimize(JSFunction* function,
                                    JavaScriptFrame* frame);
  void Optimize(JSFunction* function, OptimizationReason reason);
  void Baseline(JSFunction* function, OptimizationReason reason);

  Isolate* isolate_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_RUNTIME_PROFILER_H_
