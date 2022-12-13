// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/d8/d8-debug.h"

#include "include/v8-context.h"
#include "include/v8-isolate.h"
#include "src/debug/debug-interface.h"

namespace v8 {

DebuggerSteppingScope::DebuggerSteppingScope(Isolate* isolate,
                                             Local<Context> context,
                                             bool enabled)
    : isolate_(isolate) {
  if (!enabled) return;

  debug::SetDebugDelegate(isolate, this);
}

DebuggerSteppingScope::~DebuggerSteppingScope() {
  debug::SetDebugDelegate(isolate_, nullptr);
}

void DebuggerSteppingScope::ScriptCompiled(v8::Local<debug::Script> script,
                                           bool is_live_edited,
                                           bool has_compile_error) {
  CHECK(!is_live_edited);
  if (has_compile_error) return;

  // Step 1: Set a breakpoint at the beginning of the script.
  debug::Location location(0, 0);
  debug::BreakpointId breakId;
  CHECK(
      script->SetBreakpoint(v8::String::Empty(isolate_), &location, &breakId));
}

void DebuggerSteppingScope::BreakProgramRequested(
    v8::Local<v8::Context> paused_context,
    const std::vector<debug::BreakpointId>& inspector_break_points_hit,
    base::EnumSet<debug::BreakReason> break_reasons) {
  // Step 2: Step everytime we pause until we are done.
  debug::PrepareStep(isolate_, debug::StepAction::StepInto);
}

}  // namespace v8
