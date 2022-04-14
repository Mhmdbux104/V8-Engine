// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/trace-osr.h"

#include "src/diagnostics/code-tracer.h"
#include "src/objects/code-inl.h"
#include "src/utils/ostreams.h"

namespace v8 {
namespace internal {

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kAttemptOptimization>(
    Isolate* isolate, JSFunction function, BytecodeOffset osr_offset,
    ConcurrencyMode mode) {
  PrintF(
      CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
      "[osr] attempting optimization. function: %s, osr offset: %d, mode: %s\n",
      function.DebugNameCStr().get(), osr_offset.ToInt(), ToString(mode));
}

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kCodeUnavailable>(Isolate* isolate,
                                                     JSFunction function,
                                                     BytecodeOffset osr_offset,
                                                     ConcurrencyMode mode) {
  PrintF(CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
         "[osr] code is unavailable (failed or in progress). function: %s, osr "
         "offset: %d, mode: %s\n",
         function.DebugNameCStr().get(), osr_offset.ToInt(), ToString(mode));
}

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kEnterCode>(Isolate* isolate,
                                               JSFunction function,
                                               BytecodeOffset osr_offset,
                                               int pc_offset) {
  PrintF(CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
         "[osr] entry. function: %s, osr offset: %d, pc offset: %d\n",
         function.DebugNameCStr().get(), osr_offset.ToInt(), pc_offset);
}

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kRequestInstallation>(
    Isolate* isolate, JSFunction function, BytecodeOffset osr_offset) {
  PrintF(CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
         "[osr] requesting installation. function: %s, osr offset: %d\n",
         function.DebugNameCStr().get(), osr_offset.ToInt());
}

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kSetUrgency>(Isolate* isolate,
                                                JSFunction function,
                                                BytecodeArray bytecode,
                                                int new_urgency) {
  PrintF(CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
         "[osr] setting urgency. function: %s, old urgency: %d, new "
         "urgency: %d\n",
         function.DebugNameCStr().get(), bytecode.osr_urgency(), new_urgency);
}

// static
template <>
void TraceOsr::TraceImpl<TraceOsr::kSynchronousFallbackOnCacheMiss>(
    Isolate* isolate, JSFunction function, BytecodeOffset actual_offset,
    BytecodeOffset cached_offset) {
  PrintF(CodeTracer::Scope{isolate->GetCodeTracer()}.file(),
         "[osr] falling back to synchronous compilation due to cache miss. "
         "function: %s, requested: %d, cached: %d\n",
         function.DebugNameCStr().get(), actual_offset.ToInt(),
         cached_offset.ToInt());
}

}  // namespace internal
}  // namespace v8
