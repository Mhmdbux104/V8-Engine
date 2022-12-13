// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_D8_D8_DEBUG_H_
#define V8_D8_D8_DEBUG_H_

#include "include/v8-local-handle.h"
#include "src/debug/debug-interface.h"

namespace v8 {

class Context;
class Isolate;

// As long as this scope is active and enabled, V8 steps through all the scripts
// instead of "just" executing them.
class DebuggerSteppingScope : debug::DebugDelegate {
 public:
  DebuggerSteppingScope(Isolate* isolate, Local<Context> context, bool enabled);
  ~DebuggerSteppingScope() override;

  // debug::DebugDelegate implementation.
  void ScriptCompiled(v8::Local<debug::Script> script, bool is_live_edited,
                      bool has_compile_error) override;
  void BreakProgramRequested(
      v8::Local<v8::Context> paused_context,
      const std::vector<debug::BreakpointId>& inspector_break_points_hit,
      base::EnumSet<debug::BreakReason> break_reasons) override;

 private:
  Isolate* isolate_;
};

}  // namespace v8

#endif  // V8_D8_D8_DEBUG_H_
