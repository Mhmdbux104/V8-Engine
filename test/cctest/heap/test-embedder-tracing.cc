// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "src/api.h"
#include "src/objects-inl.h"
#include "src/objects/module.h"
#include "src/objects/script.h"
#include "src/objects/shared-function-info.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace heap {

namespace {

v8::Local<v8::Object> ConstructJSApiObject(v8::Local<v8::Context> context) {
  v8::EscapableHandleScope scope(context->GetIsolate());
  v8::Local<v8::FunctionTemplate> function_t =
      v8::FunctionTemplate::New(context->GetIsolate());
  v8::Local<v8::ObjectTemplate> instance_t = function_t->InstanceTemplate();
  instance_t->SetInternalFieldCount(2);
  v8::Local<v8::Function> function =
      function_t->GetFunction(context).ToLocalChecked();
  v8::Local<v8::Object> instance =
      function->NewInstance(context).ToLocalChecked();
  instance->SetAlignedPointerInInternalField(0, nullptr);
  instance->SetAlignedPointerInInternalField(1, nullptr);
  CHECK(!instance.IsEmpty());
  i::Handle<i::JSReceiver> js_obj = v8::Utils::OpenHandle(*instance);
  CHECK_EQ(i::JS_API_OBJECT_TYPE, js_obj->map()->instance_type());
  return scope.Escape(instance);
}

class TestEmbedderHeapTracer final : public v8::EmbedderHeapTracer {
 public:
  void RegisterV8References(
      const std::vector<std::pair<void*, void*>>& embedder_fields) final {
    embedder_fields_.insert(embedder_fields_.end(), embedder_fields.begin(),
                            embedder_fields.end());
  }

  bool AdvanceTracing(double deadline_in_ms,
                      AdvanceTracingActions actions) final {
    return false;
  }

  void TracePrologue() final {}
  void TraceEpilogue() final {}
  void AbortTracing() final {}
  void EnterFinalPause() final {}

  bool RegisteredReferenceWithFirstField(void* first_field) {
    for (auto pair : embedder_fields_) {
      if (pair.first == first_field) return true;
    }
    return false;
  }

 private:
  std::vector<std::pair<void*, void*>> embedder_fields_;
};

}  // namespace

TEST(MarkCompactCallsTracingOnMarking) {
  CcTest::InitializeVM();
  v8::Isolate* isolate = CcTest::isolate();
  TestEmbedderHeapTracer tracer;
  isolate->SetEmbedderHeapTracer(&tracer);

  v8::HandleScope scope(isolate);
  v8::Local<v8::Context> context = v8::Context::New(isolate);
  v8::Context::Scope context_scope(context);
  v8::Local<v8::Object> api_object = ConstructJSApiObject(context);
  CHECK(!api_object.IsEmpty());
  // Create aligned pointer.
  void* first_field = reinterpret_cast<void*>(0x2);
  api_object->SetAlignedPointerInInternalField(0, first_field);
  CcTest::CollectGarbage(i::OLD_SPACE);
  CHECK(tracer.RegisteredReferenceWithFirstField(first_field));
}

}  // namespace heap
}  // namespace internal
}  // namespace v8
