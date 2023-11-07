// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXTENSIONS_CPU_TRACE_EXTENSION_H_
#define V8_EXTENSIONS_CPU_TRACE_EXTENSION_H_

#include "include/v8-extension.h"
#include "src/base/strings.h"

namespace v8 {

template <typename T>
class FunctionCallbackInfo;

namespace internal {

// Expose a cpu_trace() function that exposes the addresses of two C++
// functions that can be called from JS to be used for enabling and disabling
// hardware level traces.
// Return Value: [ fn_1, fn_1_addr, fn_2, fn_2_addr ]
class CpuTraceExtension : public v8::Extension {
 public:
  explicit CpuTraceExtension(const char* fun_name)
      : v8::Extension("v8/cpu-trace",
                      BuildSource(buffer_, sizeof(buffer_), fun_name)) {}

  v8::Local<v8::FunctionTemplate> GetNativeFunctionTemplate(
      v8::Isolate* isolate, v8::Local<v8::String> name) override;

 private:
  static void Trace(const v8::FunctionCallbackInfo<v8::Value>& info);

  static const char* BuildSource(char* buf, size_t size, const char* fun_name) {
    base::SNPrintF(base::Vector<char>(buf, static_cast<int>(size)),
                   "native function %s();", fun_name);
    return buf;
  }

  char buffer_[50];
};

void V8_EXPORT
v8_cpu_trace_start(const v8::FunctionCallbackInfo<v8::Value>& info);

void V8_EXPORT
v8_cpu_trace_stop(const v8::FunctionCallbackInfo<v8::Value>& info);

}  // namespace internal
}  // namespace v8

#endif  // V8_EXTENSIONS_CPU_TRACE_EXTENSION_H_
