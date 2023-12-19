// Copyright 2023 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#ifndef V8_TRACING_TRACE_CODE_H_
#define V8_TRACING_TRACE_CODE_H_

#include "src/builtins/builtins.h"
#include "src/objects/bytecode-array.h"
#include "src/objects/instruction-stream.h"
#include "src/objects/tagged.h"
#if defined(V8_USE_PERFETTO)

#include "perfetto/base/time.h"
#include "src/handles/handles.h"
#include "src/tracing/code-data-source.h"
#include "src/tracing/code-trace-context.h"

namespace v8 {
namespace internal {
class TraceCodeUtils {
 public:
  TraceCodeUtils() = delete;

  static void TraceStub(CodeTraceContext ctx, Isolate& isolate,
                        Handle<Code> code, const char* name);

  static void TraceBuiltin(CodeTraceContext ctx, Builtin builtin);

  static void TraceInterpreterTrampoline(CodeTraceContext ctx, Isolate& isolate,
                                         Handle<Code> code,
                                         Handle<SharedFunctionInfo> info,
                                         Handle<Script> script, int line_num,
                                         int column_num);

  static void TraceCompiledCode(CodeTraceContext ctx, Isolate& isolate,
                                Handle<AbstractCode> abstract_code,
                                Handle<SharedFunctionInfo> info,
                                Handle<Script> script);
  static void TraceRegExpCode(CodeTraceContext ctx, Isolate& isolate,
                              Handle<Code> code, Handle<String> source);

  static void TraceCodeMove(CodeTraceContext ctx, Isolate& isolate,
                            Tagged<InstructionStream> source,
                            Tagged<InstructionStream> destination);

  static void TraceBytecodeMove(CodeTraceContext ctx, Isolate& isolate,
                                Tagged<BytecodeArray> source,
                                Tagged<BytecodeArray> destination);

  static CodeDataSource::TraceContext::TracePacketHandle NewTracePacket(
      CodeDataSource::TraceContext& context,
      perfetto::base::TimeNanos timestamp = perfetto::base::GetBootTimeNs());
};

}  // namespace internal
}  // namespace v8

#define TRACE_CODE_ENABLED() v8::internal::CodeDataSource::IsEnabled()

#define TRACE_STUB_CODE(isolate, code, name)                         \
  do {                                                               \
    v8::internal::CodeDataSource::Trace(                             \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {        \
          v8::internal::TraceCodeUtils::TraceStub(                   \
              v8::internal::CodeTraceContext(                        \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx), \
                  ctx.GetIncrementalState()),                        \
              (isolate), (code), (name));                            \
        });                                                          \
  } while (false)

#define TRACE_INTERPRETER_TRAMPOLINE_CODE(isolate, code, shared_info, script, \
                                          line_num, column_num)               \
  do {                                                                        \
    v8::internal::CodeDataSource::Trace(                                      \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {                 \
          v8::internal::TraceCodeUtils::TraceInterpreterTrampoline(           \
              v8::internal::CodeTraceContext(                                 \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx),          \
                  ctx.GetIncrementalState()),                                 \
              (isolate), (code), (shared_info), (script), (line_num),         \
              (column_num));                                                  \
        });                                                                   \
  } while (false)

#define TRACE_COMPILED_CODE(isolate, abstract_code, shared_info, script) \
  do {                                                                   \
    v8::internal::CodeDataSource::Trace(                                 \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {            \
          v8::internal::TraceCodeUtils::TraceCompiledCode(               \
              v8::internal::CodeTraceContext(                            \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx),     \
                  ctx.GetIncrementalState()),                            \
              (isolate), (abstract_code), (shared_info), (script));      \
        });                                                              \
  } while (false)

#define TRACE_REG_EXP_CODE(isolate, code, source)                    \
  do {                                                               \
    v8::internal::CodeDataSource::Trace(                             \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {        \
          v8::internal::TraceCodeUtils::TraceRegExpCode(             \
              v8::internal::CodeTraceContext(                        \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx), \
                  ctx.GetIncrementalState()),                        \
              (isolate), (code), (source));                          \
        });                                                          \
  } while (false)

#define TRACE_CODE_MOVE(isolate, source, destination)                \
  do {                                                               \
    v8::internal::CodeDataSource::Trace(                             \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {        \
          v8::internal::TraceCodeUtils::TraceCodeMove(               \
              v8::internal::CodeTraceContext(                        \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx), \
                  ctx.GetIncrementalState()),                        \
              (isolate), (source), (destination));                   \
        });                                                          \
  } while (false)

#define TRACE_BYTECODE_MOVE(isolate, source, destination)            \
  do {                                                               \
    v8::internal::CodeDataSource::Trace(                             \
        [&](v8::internal::CodeDataSource::TraceContext ctx) {        \
          v8::internal::TraceCodeUtils::TraceBytecodeMove(           \
              v8::internal::CodeTraceContext(                        \
                  v8::internal::TraceCodeUtils::NewTracePacket(ctx), \
                  ctx.GetIncrementalState()),                        \
              (isolate), (source), (destination));                   \
        });                                                          \
  } while (false)

#else

#define TRACE_CODE_ENABLED() false
#define TRACE_STUB_CODE(isolate, code, name)
#define TRACE_CODE(isolate, code, shared_function_info)
#define TRACE_CODE_MOVE(isolate, source, destination)
#define TRACE_BYTECODE_MOVE(isolate, source, destination)

#endif

#endif  // V8_TRACING_TRACE_CODE_H_
