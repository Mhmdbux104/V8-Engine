// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/print-extension.h"

#include "include/v8-template.h"

namespace v8 {
namespace internal {

v8::Local<v8::FunctionTemplate> PrintExtension::GetNativeFunctionTemplate(
    v8::Isolate* isolate, v8::Local<v8::String> str) {
  return v8::FunctionTemplate::New(isolate, PrintExtension::Print);
}

void PrintExtension::Print(const v8::FunctionCallbackInfo<v8::Value>& args) {
  for (int i = 0; i < args.Length(); i++) {
    if (i != 0) printf(" ");
    v8::HandleScope scope(args.GetIsolate());
    v8::String::Utf8Value str(args.GetIsolate(), args[i]);
    if (*str == nullptr) return;
    printf("%s", *str);
  }
  printf("\n");
}

}  // namespace internal
}  // namespace v8
