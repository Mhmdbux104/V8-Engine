// Copyright 2010 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/extensions/gc-extension.h"

#include "src/base/platform/platform.h"
#include "src/execution/isolate.h"
#include "src/heap/heap.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

namespace {

enum class ExecutionType { kAsync, kSync };
enum class GCType { kMajor, kMinor };

struct GCOptions {
  GCType type;
  ExecutionType execution;
};

GCOptions Parse(v8::Isolate* isolate, v8::Local<v8::Context> ctx,
                const v8::FunctionCallbackInfo<v8::Value>& args) {
  // Default values.
  auto options = GCOptions{GCType::kMajor, ExecutionType::kSync};
  bool found_options_object = false;

  if (args[0]->IsObject()) {
    auto param = v8::Local<v8::Object>::Cast(args[0]);
    auto type_key = v8::String::NewFromUtf8(isolate, "type").ToLocalChecked();
    auto execution_key =
        v8::String::NewFromUtf8(isolate, "execution").ToLocalChecked();
    if (param->Has(ctx, type_key).ToChecked() ||
        param->Has(ctx, execution_key).ToChecked()) {
      found_options_object = true;
      if (param->Get(ctx, type_key)
              .ToLocalChecked()
              ->StrictEquals(
                  v8::String::NewFromUtf8(isolate, "minor").ToLocalChecked())) {
        options.type = GCType::kMinor;
      }
      if (param->Get(ctx, execution_key)
              .ToLocalChecked()
              ->StrictEquals(
                  v8::String::NewFromUtf8(isolate, "async").ToLocalChecked())) {
        options.execution = ExecutionType::kAsync;
      }
    }
  }

  // If no options object is present default to legacy behavior.
  if (!found_options_object) {
    options.type =
        args[0]->BooleanValue(isolate) ? GCType::kMinor : GCType::kMajor;
  }

  return options;
}

void InvokeGC(v8::Isolate* isolate, GCType type,
              v8::EmbedderHeapTracer::EmbedderStackState embedder_stack_state) {
  Heap* heap = reinterpret_cast<Isolate*>(isolate)->heap();
  switch (type) {
    case GCType::kMinor:
      heap->CollectGarbage(i::NEW_SPACE, i::GarbageCollectionReason::kTesting,
                           kGCCallbackFlagForced);
      break;
    case GCType::kMajor:
      heap->SetEmbedderStackStateForNextFinalizaton(embedder_stack_state);
      heap->PreciseCollectAllGarbage(i::Heap::kNoGCFlags,
                                     i::GarbageCollectionReason::kTesting,
                                     kGCCallbackFlagForced);
      break;
  }
}

class AsyncGC final : public CancelableTask {
 public:
  ~AsyncGC() final = default;

  AsyncGC(v8::Isolate* isolate, v8::Local<v8::Context> ctx,
          v8::Local<v8::Promise::Resolver> resolver, GCType type)
      : CancelableTask(reinterpret_cast<Isolate*>(isolate)),
        isolate_(isolate),
        ctx_(isolate, ctx),
        resolver_(isolate, resolver),
        type_(type) {}

  void RunInternal() final {
    v8::HandleScope scope(isolate_);
    InvokeGC(isolate_, type_,
             v8::EmbedderHeapTracer::EmbedderStackState::kEmpty);
    auto resolver = v8::Local<v8::Promise::Resolver>::New(isolate_, resolver_);
    auto ctx = Local<v8::Context>::New(isolate_, ctx_);
    resolver->Resolve(ctx, v8::Undefined(isolate_)).ToChecked();
  }

 private:
  v8::Isolate* isolate_;
  v8::Persistent<v8::Context> ctx_;
  v8::Persistent<v8::Promise::Resolver> resolver_;
  GCType type_;

  DISALLOW_COPY_AND_ASSIGN(AsyncGC);
};

}  // namespace

v8::Local<v8::FunctionTemplate> GCExtension::GetNativeFunctionTemplate(
    v8::Isolate* isolate, v8::Local<v8::String> str) {
  return v8::FunctionTemplate::New(isolate, GCExtension::GC);
}

void GCExtension::GC(const v8::FunctionCallbackInfo<v8::Value>& args) {
  v8::Isolate* isolate = args.GetIsolate();
  v8::HandleScope scope(isolate);
  auto ctx = isolate->GetCurrentContext();

  auto options = Parse(isolate, ctx, args);
  switch (options.execution) {
    case ExecutionType::kSync:
      InvokeGC(isolate, options.type,
               v8::EmbedderHeapTracer::EmbedderStackState::kUnknown);
      break;
    case ExecutionType::kAsync: {
      auto resolver = v8::Promise::Resolver::New(isolate->GetCurrentContext())
                          .ToLocalChecked();
      args.GetReturnValue().Set(resolver->GetPromise());
      auto task_runner =
          V8::GetCurrentPlatform()->GetForegroundTaskRunner(isolate);
      CHECK(task_runner->NonNestableTasksEnabled());
      task_runner->PostNonNestableTask(
          base::make_unique<AsyncGC>(isolate, ctx, resolver, options.type));
    } break;
  }
}

}  // namespace internal
}  // namespace v8
