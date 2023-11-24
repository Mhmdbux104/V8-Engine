// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/extensions/cpu-trace-extension.h"

#include "include/v8-function.h"
#include "include/v8-isolate.h"
#include "include/v8-template.h"
#include "src/api/api.h"
#include "v8-primitive.h"

namespace v8 {
namespace internal {

v8::Local<v8::FunctionTemplate> CpuTraceExtension::GetNativeFunctionTemplate(
    v8::Isolate* isolate, v8::Local<v8::String> str) {
  return v8::FunctionTemplate::New(isolate, CpuTraceExtension::Trace);
}

void CpuTraceExtension::Trace(const v8::FunctionCallbackInfo<v8::Value>& info) {
  DCHECK(ValidateCallbackInfo(info));
  auto isolate = info.GetIsolate();
  auto context = isolate->GetCurrentContext();
  Local<v8::Array> results = v8::Array::New(isolate, 3);

  Local<v8::FunctionTemplate> start_tmpl =
      v8::FunctionTemplate::New(isolate, v8_cpu_trace_start);
  Local<v8::FunctionTemplate> stop_tmpl =
      v8::FunctionTemplate::New(isolate, v8_cpu_trace_stop);
  results->Set(context, 0, start_tmpl->GetFunction(context).ToLocalChecked())
      .ToChecked();
  results
      ->Set(context, 1,
            v8::BigInt::New(isolate,
                            reinterpret_cast<Address>(v8_cpu_trace_start)))
      .ToChecked();
  results->Set(context, 2, stop_tmpl->GetFunction(context).ToLocalChecked())
      .ToChecked();
  results
      ->Set(context, 3,
            v8::BigInt::New(isolate,
                            reinterpret_cast<Address>(v8_cpu_trace_stop)))
      .ToChecked();
  info.GetReturnValue().Set(results);
}

void v8_cpu_trace_start(const v8::FunctionCallbackInfo<v8::Value>& info) {
  TRACE_EVENT_INSTANT("v8.perf", "v8_cpu_trace_start");
}

void v8_cpu_trace_stop(const v8::FunctionCallbackInfo<v8::Value>& info) {
  TRACE_EVENT_INSTANT("v8.perf", "v8_cpu_trace_stop");
}

}  // namespace internal
}  // namespace v8
