// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <thread>

#include "include/libplatform/libplatform.h"
#include "include/v8-context.h"
#include "include/v8-initialization.h"
#include "include/v8-isolate.h"
#include "include/v8-local-handle.h"
#include "include/v8-primitive.h"
#include "include/v8-script.h"

v8::MaybeLocal<v8::Module> module_instantiate(
    v8::Local<v8::Context> context, v8::Local<v8::String> specifier,
    v8::Local<v8::FixedArray> import_assertions,
    v8::Local<v8::Module> referrer) {
  return v8::MaybeLocal<v8::Module>();
}

std::mutex mutex;
std::condition_variable cv;
v8::Isolate* isolate_handle;

void v8_thread(int argc, char** argv) {
  v8::V8::InitializeICUDefaultLocation(argv[0]);
  v8::V8::InitializeExternalStartupData(argv[0]);
  auto platform = v8::platform::NewDefaultPlatform();
  v8::V8::InitializePlatform(platform.get());
  v8::V8::Initialize();

  v8::Isolate::CreateParams params;
  params.array_buffer_allocator_shared =
      std::shared_ptr<v8::ArrayBuffer::Allocator>(
          v8::ArrayBuffer::Allocator::NewDefaultAllocator());
  v8::Isolate* isolate = v8::Isolate::New(params);
  v8::HandleScope scope(isolate);

  v8::Local<v8::Context> context = v8::Context::New(isolate);
  v8::Context::Scope context_scope(context);

  v8::Local<v8::Module> module;
  {
    auto module_code = v8::String::NewFromUtf8Literal(
        isolate,
        "// You need TLA to reproduce this crash.\n"
        "await Promise.resolve();\n");
    auto origin_string = v8::String::NewFromUtf8Literal(isolate, "test.js");
    v8::ScriptOrigin script_origin(isolate, origin_string, 0, 0, false, 0,
                                   v8::Undefined(isolate), false, false, true);
    v8::ScriptCompiler::Source source(module_code, script_origin);
    module =
        v8::ScriptCompiler::CompileModule(isolate, &source).ToLocalChecked();
  }

  module->InstantiateModule(context, module_instantiate).ToChecked();

  {
    std::lock_guard<std::mutex> lock(mutex);
    isolate_handle = isolate;
  }
  cv.notify_one();

  module->Evaluate(context).ToLocalChecked();
}

int main(int argc, char** argv) {
  std::thread thread_handle(v8_thread, argc, argv);

  {
    std::unique_lock<std::mutex> lock(mutex);
    cv.wait(lock);
  }
  isolate_handle->TerminateExecution();

  thread_handle.join();

  return 0;
}
