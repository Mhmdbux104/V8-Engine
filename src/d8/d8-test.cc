// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/d8/d8.h"

#include "include/v8-fast-api-calls.h"

namespace v8 {

namespace {
class FastCApiObject {
 public:
#ifdef V8_ENABLE_FP_PARAMS_IN_C_LINKAGE
  static double AddAllFastCallback(v8::ApiObject receiver, bool should_fallback,
                                   int32_t arg_i32, uint32_t arg_u32,
                                   int64_t arg_i64, uint64_t arg_u64,
                                   float arg_f32, double arg_f64,
                                   v8::FastApiCallbackOptions& options) {
    FastCApiObject* self =
        UnwrapObject(reinterpret_cast<v8::Object*>(&receiver));
    if (self == nullptr || should_fallback) {
      options.fallback = 1;
      return 0;
    }

    self->fast_call_count_++;

    return arg_i32 + arg_u32 + arg_i64 + arg_u64 + arg_f32 + arg_f64;
  }
  static void AddAllSlowCallback(
      const v8::FunctionCallbackInfo<v8::Value>& args) {
    Isolate* isolate = args.GetIsolate();
    static const int kExpectedArgumentsCount = 6, kFallback = 1;
    if (args.Length() < kExpectedArgumentsCount + kFallback) {
      isolate->ThrowException(v8::Exception::Error(
          String::NewFromUtf8(isolate, "Expected 7 arguments.")
              .ToLocalChecked()));
      return;
    }
    for (int i = kFallback; i < kExpectedArgumentsCount; ++i) {
      if (!args[i]->IsNumber()) {
        isolate->ThrowException(v8::Exception::Error(
            String::NewFromUtf8(isolate,
                                "Expected only numbers as actual arguments.")
                .ToLocalChecked()));
        return;
      }
    }
    FastCApiObject* self = UnwrapObject(*args.This());
    self->slow_call_count_++;

    HandleScope handle_scope(isolate);

    double sum = 0;
    sum += args[1]->Int32Value(isolate->GetCurrentContext()).FromJust();
    sum += args[2]->Uint32Value(isolate->GetCurrentContext()).FromJust();
    sum += args[3]->IntegerValue(isolate->GetCurrentContext()).FromJust();
    sum += args[4]->IntegerValue(isolate->GetCurrentContext()).FromJust();
    sum += args[5]->NumberValue(isolate->GetCurrentContext()).FromJust();
    sum += args[6]->NumberValue(isolate->GetCurrentContext()).FromJust();

    args.GetReturnValue().Set(v8::Number::New(isolate, sum));
  }
#else   // V8_ENABLE_FP_PARAMS_IN_C_LINKAGE
  static int AddAllFastCallback(v8::ApiObject receiver, bool should_fallback,
                                int32_t arg_i32, uint32_t arg_u32,
                                v8::FastApiCallbackOptions& options) {
    FastCApiObject* self =
        UnwrapObject(reinterpret_cast<v8::Object*>(&receiver));
    if (self == nullptr || should_fallback) {
      options.fallback = 1;
      return 0;
    }

    self->fast_call_count_++;

    return arg_i32 + arg_u32;
  }
  static void AddAllSlowCallback(
      const v8::FunctionCallbackInfo<v8::Value>& args) {
    Isolate* isolate = args.GetIsolate();
    static const int kExpectedArgumentsCount = 2, kFallback = 1;
    if (args.Length() < kExpectedArgumentsCount + kFallback) {
      isolate->ThrowException(v8::Exception::Error(
          String::NewFromUtf8(isolate, "Expected 3 arguments.")
              .ToLocalChecked()));
      return;
    }
    for (int i = kFallback; i < kExpectedArgumentsCount; ++i) {
      if (!args[i]->IsNumber()) {
        isolate->ThrowException(v8::Exception::Error(
            String::NewFromUtf8(isolate,
                                "Expected only numbers as actual arguments.")
                .ToLocalChecked()));
        return;
      }
    }
    FastCApiObject* self = UnwrapObject(*args.This());
    self->slow_call_count_++;

    HandleScope handle_scope(isolate);

    int sum = 0;
    sum += args[1]->Int32Value(isolate->GetCurrentContext()).FromJust();
    sum += args[2]->Uint32Value(isolate->GetCurrentContext()).FromJust();

    args.GetReturnValue().Set(v8::Number::New(isolate, sum));
  }
#endif  // V8_ENABLE_FP_PARAMS_IN_C_LINKAGE

  static void FastCallCount(const v8::FunctionCallbackInfo<v8::Value>& args) {
    FastCApiObject* self = UnwrapObject(*args.This());
    args.GetReturnValue().Set(
        v8::Number::New(args.GetIsolate(), self->fast_call_count()));
  }
  static void SlowCallCount(const v8::FunctionCallbackInfo<v8::Value>& args) {
    FastCApiObject* self = UnwrapObject(*args.This());
    args.GetReturnValue().Set(
        v8::Number::New(args.GetIsolate(), self->slow_call_count()));
  }
  static void ResetCounts(const v8::FunctionCallbackInfo<v8::Value>& args) {
    FastCApiObject* self = UnwrapObject(*args.This());
    self->reset_counts();
    args.GetReturnValue().Set(Undefined(args.GetIsolate()));
  }

  int fast_call_count() const { return fast_call_count_; }
  int slow_call_count() const { return slow_call_count_; }
  void reset_counts() {
    fast_call_count_ = 0;
    slow_call_count_ = 0;
  }

  static const int kV8WrapperObjectIndex = 1;

 private:
  static FastCApiObject* UnwrapObject(v8::Object* object) {
    i::Address addr = *reinterpret_cast<i::Address*>(object);
    auto instance_type = i::Internals::GetInstanceType(addr);
    if (instance_type != i::Internals::kJSObjectType &&
        instance_type != i::Internals::kJSApiObjectType &&
        instance_type != i::Internals::kJSSpecialApiObjectType)
      return nullptr;
    FastCApiObject* wrapped = reinterpret_cast<FastCApiObject*>(
        object->GetAlignedPointerFromInternalField(kV8WrapperObjectIndex));
    CHECK_NOT_NULL(wrapped);
    return wrapped;
  }
  int fast_call_count_ = 0, slow_call_count_ = 0;
};

// The object is statically initialized for simplicity, typically the embedder
// will take care of managing their C++ objects lifetime.
FastCApiObject kFastCApiObject;
}  // namespace

void CreateObject(const FunctionCallbackInfo<Value>& info) {
  v8::Local<v8::Object> api_object = info.This();
  api_object->SetAlignedPointerInInternalField(
      FastCApiObject::kV8WrapperObjectIndex,
      reinterpret_cast<void*>(&kFastCApiObject));
  info.GetReturnValue().Set(api_object);
}

Local<ObjectTemplate> Shell::CreateTestFastCApiTemplate(Isolate* isolate) {
  Local<ObjectTemplate> api_template = ObjectTemplate::New(isolate);
  api_template->SetInternalFieldCount(FastCApiObject::kV8WrapperObjectIndex +
                                      1);
  {
    v8::CFunction c_func =
        v8::CFunction::Make(FastCApiObject::AddAllFastCallback);
    // TODO(mslekova): Replace with lazy initialization of the wrapped object.
    api_template->Set(isolate, "create",
                      FunctionTemplate::New(isolate, CreateObject));
    api_template->Set(
        isolate, "add_all",
        FunctionTemplate::New(
            isolate, FastCApiObject::AddAllSlowCallback, v8::Local<v8::Value>(),
            v8::Local<v8::Signature>(), 1, v8::ConstructorBehavior::kThrow,
            v8::SideEffectType::kHasSideEffect, &c_func));
    api_template->Set(
        isolate, "fast_call_count",
        FunctionTemplate::New(isolate, FastCApiObject::FastCallCount));
    api_template->Set(
        isolate, "slow_call_count",
        FunctionTemplate::New(isolate, FastCApiObject::SlowCallCount));
    api_template->Set(
        isolate, "reset_counts",
        FunctionTemplate::New(isolate, FastCApiObject::ResetCounts));
  }

  return api_template;
}

}  // namespace v8
