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

#include "src/tracing/code-trace-context.h"

#include "perfetto/base/time.h"
#include "protos/perfetto/trace/profiling/profile_common.pbzero.h"
#include "protos/perfetto/trace/trace_packet.pbzero.h"
#include "protos/perfetto/trace/trace_packet_defaults.pbzero.h"
#include "src/execution/isolate.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {
namespace {

using ::perfetto::protos::pbzero::BuiltinClock;
using ::perfetto::protos::pbzero::TracePacket;
using ::perfetto::protos::pbzero::V8Function;
using ::perfetto::protos::pbzero::V8Script;

V8Function::Kind GetFunctionKind(Tagged<SharedFunctionInfo> info) {
  // TODO(carlscab): How do we get the script level function?
  switch (info->kind()) {
    case FunctionKind::kNormalFunction:
    case FunctionKind::kModule:
    case FunctionKind::kAsyncModule:
    case FunctionKind::kBaseConstructor:
    case FunctionKind::kDefaultBaseConstructor:
    case FunctionKind::kDefaultDerivedConstructor:
    case FunctionKind::kDerivedConstructor:
    case FunctionKind::kGetterFunction:
    case FunctionKind::kStaticGetterFunction:
    case FunctionKind::kSetterFunction:
    case FunctionKind::kStaticSetterFunction:
    case FunctionKind::kArrowFunction:
    case FunctionKind::kAsyncArrowFunction:
    case FunctionKind::kAsyncFunction:
    case FunctionKind::kAsyncConciseMethod:
    case FunctionKind::kStaticAsyncConciseMethod:
    case FunctionKind::kAsyncConciseGeneratorMethod:
    case FunctionKind::kStaticAsyncConciseGeneratorMethod:
    case FunctionKind::kAsyncGeneratorFunction:
    case FunctionKind::kGeneratorFunction:
    case FunctionKind::kConciseGeneratorMethod:
    case FunctionKind::kStaticConciseGeneratorMethod:
    case FunctionKind::kConciseMethod:
    case FunctionKind::kStaticConciseMethod:
    case FunctionKind::kClassMembersInitializerFunction:
    case FunctionKind::kClassStaticInitializerFunction:
      return V8Function::KIND_JS_FUNCTION;
    case FunctionKind::kInvalid:
      return V8Function::KIND_UNKNOWN;
  }
}

V8Script::Kind GetScriptKind(Tagged<Script> script) {
  if (script->compilation_type() == Script::CompilationType::kEval) {
    return V8Script::KIND_JS_EVAL;
  }

  // TODO(carlscab): How do we detect KIND_JS_MODULE?

  switch (script->type()) {
    case Script::Type::kNative:
      return V8Script::KIND_JS_NATIVE;
    case Script::Type::kExtension:
      return V8Script::KIND_JS_EXTENSION;
    case Script::Type::kNormal:
      return V8Script::KIND_JS_NORMAL;
#if V8_ENABLE_WEBASSEMBLY
    case Script::Type::kWasm:
      return V8Script::KIND_WASAM;
#endif  // V8_ENABLE_WEBASSEMBLY
    case Script::Type::kInspector:
      return V8Script::KIND_JS_INSPECTOR;
  }
}
}  // namespace

CodeTraceContext::CodeTraceContext(
    CodeDataSource::TraceContext::TracePacketHandle trace_packet,
    CodeDataSourceIncrementalState* incremental_state)
    : trace_packet_(std::move(trace_packet)),
      incremental_state_(*incremental_state) {}

CodeTraceContext::~CodeTraceContext() {
  auto& serialized_interned_data = incremental_state_.serialized_interned_data;
  if (PERFETTO_LIKELY(serialized_interned_data.empty())) return;

  auto ranges = serialized_interned_data.GetRanges();
  trace_packet_->AppendScatteredBytes(
      perfetto::protos::pbzero::TracePacket::kInternedDataFieldNumber,
      &ranges[0], ranges.size());
  serialized_interned_data.Reset();
}

uint64_t CodeTraceContext::InternFunction(const std::string& name,
                                          V8Function::Kind kind) {
  uint64_t name_iid = InternFunctionName(name);
  auto [it, was_inserted] = incremental_state_.functions.emplace(
      CodeDataSourceIncrementalState::Function{name_iid, kind, 0, 0, 0},
      incremental_state_.next_function_iid());
  const uint64_t iid = it->second;
  if (!was_inserted) {
    return iid;
  }
  auto* function_proto =
      incremental_state_.serialized_interned_data->add_v8_function();
  function_proto->set_iid(iid);
  function_proto->set_name_iid(name_iid);
  function_proto->set_kind(kind);

  return iid;
}

uint64_t CodeTraceContext::InternFunction(uint64_t script_iid,
                                          Tagged<SharedFunctionInfo> info,
                                          int line_num, int column_num) {
  uint64_t name_iid = InternFunctionName(info->DebugNameCStr().get());
  V8Function::Kind kind = GetFunctionKind(info);

  auto [it, was_inserted] = incremental_state_.functions.emplace(
      CodeDataSourceIncrementalState::Function{name_iid, kind, script_iid,
                                               line_num, column_num},
      incremental_state_.next_function_iid());
  const uint64_t iid = it->second;
  if (!was_inserted) {
    return iid;
  }

  auto* function_proto =
      incremental_state_.serialized_interned_data->add_v8_function();
  function_proto->set_iid(iid);
  function_proto->set_name_iid(name_iid);
  function_proto->set_kind(kind);
  function_proto->set_script_iid(script_iid);
  if (line_num != 0) {
    function_proto->set_line_num(line_num);
  }
  if (column_num != 0) {
    function_proto->set_column_num(column_num);
  }

  return iid;
}

uint64_t CodeTraceContext::InternIsolate(Isolate& isolate) {
  auto [it, was_inserted] = incremental_state_.isolates.emplace(
      isolate.id(), incremental_state_.next_isolate_iid());
  uint64_t iid = it->second;
  if (!was_inserted) {
    return iid;
  }

  auto* isolate_proto =
      incremental_state_.serialized_interned_data->add_v8_isolate();
  isolate_proto->set_iid(iid);
  isolate_proto->set_pid(base::OS::GetCurrentProcessId());
  isolate_proto->set_isolate_id(isolate.id());
  isolate_proto->set_embedded_blob_code_start_address(
      reinterpret_cast<uint64_t>(isolate.embedded_blob_code()));
  isolate_proto->set_embedded_blob_code_size(isolate.embedded_blob_code_size());
  if (auto* code_range = isolate.heap()->code_range(); code_range != nullptr) {
    auto* v8_code_range = isolate_proto->set_code_range();
    v8_code_range->set_base_address(code_range->base());
    v8_code_range->set_size(code_range->size());
    if (auto* embedded_builtins_start = code_range->embedded_blob_code_copy();
        embedded_builtins_start != nullptr) {
      v8_code_range->set_embedded_blob_code_copy_start_address(
          reinterpret_cast<uint64_t>(embedded_builtins_start));
    }
  }

  // TODO(carlscab): Do Builtins::EmitCodeCreateEvents(isolate)

  return iid;
}

uint64_t CodeTraceContext::InternScript(Isolate& isolate,
                                        Tagged<Script> script) {
  auto [it, was_inserted] = incremental_state_.scripts.emplace(
      CodeDataSourceIncrementalState::ScriptUniqueId{isolate.id(),
                                                     script->id()},
      incremental_state_.next_script_iid());
  uint64_t iid = it->second;
  if (!was_inserted) {
    return iid;
  }

  auto* proto = incremental_state_.serialized_interned_data->add_v8_script();
  proto->set_iid(iid);
  proto->set_script_id(script->id());
  proto->set_kind(GetScriptKind(script));
  proto->set_name(IsString(script->name())
                      ? String::cast(script->name())->ToCString().get()
                      : "");
  if (IsString(script->source())) {
    proto->set_source(String::cast(script->source())->ToCString().get());
  }

  return iid;
}

uint64_t CodeTraceContext::InternFunctionName(const std::string& name) {
  auto [it, was_inserted] = incremental_state_.function_names.emplace(
      name, incremental_state_.next_function_name_iid());
  uint64_t iid = it->second;
  if (!was_inserted) {
    return iid;
  }

  auto* v8_function_name =
      incremental_state_.serialized_interned_data->add_v8_function_name();
  v8_function_name->set_iid(iid);
  v8_function_name->set_str(name);

  return iid;
}

}  // namespace internal
}  // namespace v8
