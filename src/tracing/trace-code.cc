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

#include "src/tracing/trace-code.h"

#include "perfetto/base/time.h"
#include "perfetto/protozero/message_handle.h"
#include "protos/perfetto/trace/chrome/v8.pbzero.h"
#include "protos/perfetto/trace/trace_packet.pbzero.h"
#include "protos/perfetto/trace/trace_packet_defaults.pbzero.h"
#include "src/builtins/builtins.h"
#include "src/common/assert-scope.h"
#include "src/common/ptr-compr-inl.h"
#include "src/execution/isolate.h"
#include "src/objects/code-inl.h"
#include "src/objects/code-kind.h"
#include "src/objects/tagged.h"
#include "src/snapshot/embedded/embedded-data.h"
#include "src/tracing/code-data-source.h"
#include "src/tracing/code-trace-context.h"

namespace v8 {
namespace internal {
namespace {
using ::perfetto::protos::pbzero::BuiltinClock;
using ::perfetto::protos::pbzero::TracePacket;
using ::perfetto::protos::pbzero::V8Code;
using ::perfetto::protos::pbzero::V8Function;
using ::perfetto::protos::pbzero::V8Script;

V8Code::Kind GetCodeKind(CodeKind kind) {
  switch (kind) {
    case CodeKind::BYTECODE_HANDLER:
      return V8Code::KIND_BYTECODE_HANDLER;
    case CodeKind::FOR_TESTING:
      return V8Code::KIND_FOR_TESTING;
    case CodeKind::BUILTIN:
      return V8Code::KIND_BUILTIN;
    case CodeKind::REGEXP:
      return V8Code::KIND_REGEXP;
    case CodeKind::WASM_FUNCTION:
      return V8Code::KIND_WASM_FUNCTION;
    case CodeKind::WASM_TO_CAPI_FUNCTION:
      return V8Code::KIND_WASM_TO_CAPI_FUNCTION;
    case CodeKind::WASM_TO_JS_FUNCTION:
      return V8Code::KIND_WASM_TO_JS_FUNCTION;
    case CodeKind::JS_TO_WASM_FUNCTION:
      return V8Code::KIND_JS_TO_WASM_FUNCTION;
    case CodeKind::JS_TO_JS_FUNCTION:
      return V8Code::KIND_JS_TO_JS_FUNCTION;
    case CodeKind::C_WASM_ENTRY:
      return V8Code::KIND_C_WASM_ENTRY;
    case CodeKind::INTERPRETED_FUNCTION:
      return V8Code::KIND_INTERPRETED_FUNCTION;
    case CodeKind::BASELINE:
      return V8Code::KIND_BASELINE;
    case CodeKind::MAGLEV:
      return V8Code::KIND_MAGLEV;
    case CodeKind::TURBOFAN:
      return V8Code::KIND_TURBOFAN;
  }

  return V8Code::KIND_UNKNOWN;
}

void WriteCode(Tagged<Code> code, V8Code& code_proto) {
  CodeKind kind = code->kind();
  if (v8_flags.interpreted_frames_native_stack && kind == CodeKind::BUILTIN &&
      code->has_instruction_stream()) {
    DCHECK_EQ(code->builtin_id(), Builtin::kInterpreterEntryTrampoline);
    kind = CodeKind::INTERPRETED_FUNCTION;
  }

  code_proto.set_kind(GetCodeKind(code->kind()));
  code_proto.set_instruction_start(code->instruction_start());
  code_proto.set_instruction_size_bytes(code->instruction_size());
  code_proto.set_instructions(
      reinterpret_cast<const uint8_t*>(code->instruction_start()),
      code->instruction_size());
}

void WriteBytecode(Tagged<BytecodeArray> code, V8Code& code_proto) {
  code_proto.set_kind(V8Code::KIND_INTERPRETED_FUNCTION);
  code_proto.set_instruction_start(code->GetFirstBytecodeAddress());
  code_proto.set_instruction_size_bytes(code->length());
  code_proto.set_instructions(
      reinterpret_cast<const uint8_t*>(code->GetFirstBytecodeAddress()),
      code->length());
}

}  // namespace

// static
CodeDataSource::TraceContext::TracePacketHandle TraceCodeUtils::NewTracePacket(
    CodeDataSource::TraceContext& context,
    perfetto::base::TimeNanos timestamp) {
  CodeDataSourceIncrementalState* inc_state = context.GetIncrementalState();
  auto packet = context.NewTracePacket();
  if (inc_state->initialized) {
    packet->set_sequence_flags(TracePacket::SEQ_NEEDS_INCREMENTAL_STATE);
    return packet;
  }

  inc_state->initialized = true;
  packet->set_sequence_flags(TracePacket::SEQ_INCREMENTAL_STATE_CLEARED);
  packet->set_trace_packet_defaults()->set_timestamp_clock_id(
      BuiltinClock::BUILTIN_CLOCK_BOOTTIME);
  return packet;
}

// static
void TraceCodeUtils::TraceStub(CodeTraceContext ctx, Isolate& isolate,
                               Handle<Code> code, const char* name) {
  if (!name) return;
  DisallowGarbageCollection no_gc;
  auto* code_proto = ctx.set_code();
  code_proto->set_isolate_iid(ctx.InternIsolate(isolate));
  code_proto->set_function_iid(
      ctx.InternFunction(name, V8Function::KIND_INTERNAL));
  WriteCode(*code, *code_proto);
}

// static
void TraceCodeUtils::TraceInterpreterTrampoline(CodeTraceContext ctx,
                                                Isolate& isolate,
                                                Handle<Code> code,
                                                Handle<SharedFunctionInfo> info,
                                                Handle<Script> script,
                                                int line_num, int column_num) {
  DisallowGarbageCollection no_gc;
  auto* code_proto = ctx.set_code();
  code_proto->set_isolate_iid(ctx.InternIsolate(isolate));
  code_proto->set_function_iid(ctx.InternFunction(
      ctx.InternScript(isolate, *script), *info, line_num, column_num));
  WriteCode(*code, *code_proto);
}

// static
void TraceCodeUtils::TraceCompiledCode(CodeTraceContext ctx, Isolate& isolate,
                                       Handle<AbstractCode> abstract_code,
                                       Handle<SharedFunctionInfo> info,
                                       Handle<Script> script) {
  Script::PositionInfo pos;
  Script::GetPositionInfo(script, info->StartPosition(), &pos);

  DisallowGarbageCollection no_gc;
  auto* code_proto = ctx.set_code();
  code_proto->set_isolate_iid(ctx.InternIsolate(isolate));
  code_proto->set_function_iid(ctx.InternFunction(
      ctx.InternScript(isolate, *script), *info, pos.line + 1, pos.column + 1));

  if (IsCode(*abstract_code)) {
    WriteCode(abstract_code->GetCode(), *code_proto);
  } else {
    DCHECK(IsBytecodeArray(*abstract_code));
    WriteBytecode(abstract_code->GetBytecodeArray(), *code_proto);
  }
}
// static
void TraceCodeUtils::TraceRegExpCode(CodeTraceContext ctx, Isolate& isolate,
                                     Handle<Code> code, Handle<String> source) {
  DisallowGarbageCollection no_gc;
  auto* code_proto = ctx.set_code();
  code_proto->set_isolate_iid(ctx.InternIsolate(isolate));
  code_proto->set_kind(V8Code::KIND_REGEXP);
  code_proto->set_instruction_start(code->instruction_start());
  code_proto->set_instruction_size_bytes(code->instruction_size());
  code_proto->set_instructions(
      reinterpret_cast<const uint8_t*>(code->instruction_start()),
      code->instruction_size());
  // code_proto->set_source(source->ToCString().get());
}

// static
void TraceCodeUtils::TraceBuiltin(CodeTraceContext ctx, Builtin builtin) {
  const V8Code::Kind kind = builtin < Builtin::kFirstBytecodeHandler
                                ? V8Code::KIND_BUILTIN
                                : V8Code::KIND_BYTECODE_HANDLER;
  EmbeddedData data = EmbeddedData::FromBlob();
  ctx.InternFunction(Builtins::name(builtin), V8Function::KIND_INTERNAL);

  auto* code_proto = ctx.set_code();
  code_proto->set_kind(kind);
  code_proto->set_instruction_start(data.InstructionStartOf(builtin));
  code_proto->set_instruction_size_bytes(data.InstructionSizeOf(builtin));
  code_proto->set_instructions(
      reinterpret_cast<const uint8_t*>(data.InstructionStartOf(builtin)),
      data.InstructionSizeOf(builtin));
}

// static
void TraceCodeUtils::TraceCodeMove(CodeTraceContext ctx, Isolate& isolate,
                                   Tagged<InstructionStream> source,
                                   Tagged<InstructionStream> destination) {
  auto* code_move = ctx.set_code_move();
  code_move->set_isolate_iid(ctx.InternIsolate(isolate));
  code_move->set_from_instruction_start_address(source->instruction_start());
  code_move->set_to_instruction_start_address(destination->instruction_start());
  Tagged<Code> code = destination->code(AcquireLoadTag());
  code_move->set_instruction_size_bytes(code->instruction_size());
  code_move->set_to_instructions(
      reinterpret_cast<const uint8_t*>(code->instruction_start()),
      code->instruction_size());
}

// static
void TraceCodeUtils::TraceBytecodeMove(CodeTraceContext ctx, Isolate& isolate,
                                       Tagged<BytecodeArray> source,
                                       Tagged<BytecodeArray> destination) {
  auto* code_move = ctx.set_code_move();
  code_move->set_isolate_iid(ctx.InternIsolate(isolate));
  code_move->set_from_instruction_start_address(
      source->GetFirstBytecodeAddress());
  code_move->set_to_instruction_start_address(
      destination->GetFirstBytecodeAddress());
  code_move->set_instruction_size_bytes(destination->length());
  code_move->set_to_instructions(
      reinterpret_cast<const uint8_t*>(destination->GetFirstBytecodeAddress()),
      destination->length());
}
}  // namespace internal
}  // namespace v8
