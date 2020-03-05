// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-debug-evaluate.h"

#include <bits/stdint-uintn.h>

#include "src/api/api-inl.h"
#include "src/wasm/wasm-arguments.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-result.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace {
static i::Handle<i::String> v8_str(i::Isolate* isolate, const char* str) {
  return isolate->factory()->NewStringFromAsciiChecked(str);
}

template <typename T>
static void ignore(T) {}

struct APIProxy {
  APIProxy(Isolate* isolate, wasm::ErrorThrower* thrower)
      : thrower_(*thrower), isolate_(isolate) {}

  static void GetMemoryTrampoline(
      const v8::FunctionCallbackInfo<v8::Value>& args) {
    auto& proxy = getProxy(args);

    uint32_t offset = proxy.getArgAsNumber(args, 0).ToChecked();
    uint32_t size = proxy.getArgAsNumber(args, 1).ToChecked();
    uint32_t result = proxy.getArgAsNumber(args, 2).ToChecked();

    proxy.__getMemory(offset, size, result);
    // FIXME trap on error
  }

  void __getMemory(uint32_t offset, uint32_t size, uint32_t result) {
    // Check all overflows
    if (offset + size < size || offset + size < offset ||
        result + size < result || result + size < size ||
        result + size > debuggee_->memory_size() ||
        offset + size > evaluator_->memory_size()) {
      thrower_.RuntimeError("Illegal access to out-of-bounds memory");
      return;
    }

    std::cerr << "PROXY: Reading " << size << " bytes from offset " << offset
              << " into " << result << "\n";
    for (uint32_t x = 0; x < size; ++x) {
      std::cerr << "Read "
                << static_cast<int>(debuggee_->memory_start()[offset + x])
                << " from memory\n";
      evaluator_->memory_start()[result + x] =
          debuggee_->memory_start()[offset + x];
    }
  }

  template <typename CallableT>
  Handle<JSReceiver> installCallback(CallableT callback) {
    v8::Isolate* api_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
    auto context = api_isolate->GetCurrentContext();
    std::string data;
    v8::Local<v8::Function> func =
        v8::Function::New(context, callback,
                          v8::External::New(api_isolate, this))
            .ToLocalChecked();

    return Utils::OpenHandle(*func);
  }

  Handle<JSObject> createImports() {
    i::Handle<i::JSObject> imports_obj =
        isolate_->factory()->NewJSObject(isolate_->object_function());
    i::Handle<i::JSObject> import_module_obj =
        isolate_->factory()->NewJSObject(isolate_->object_function());
    ignore(i::Object::SetProperty(isolate_, imports_obj, v8_str(isolate_, ""),
                                  import_module_obj));

    ignore(i::Object::SetProperty(
        isolate_, import_module_obj, v8_str(isolate_, "__getMemory"),
        installCallback(APIProxy::GetMemoryTrampoline)));
    return imports_obj;
  }

  void setInstances(Handle<WasmInstanceObject> evaluator,
                    Handle<WasmInstanceObject> debuggee) {
    evaluator_ = evaluator;
    debuggee_ = debuggee;
  }

 private:
  Maybe<double> getArgAsNumber(const v8::FunctionCallbackInfo<v8::Value>& args,
                               int index) {
    v8::Local<v8::Value> source = args[index];
    if (!source->IsNumber())
      thrower_.TypeError("Argument %d must be a number", index);

    v8::Isolate* api_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
    return source->NumberValue(api_isolate->GetCurrentContext());
  }

  static APIProxy& getProxy(const v8::FunctionCallbackInfo<v8::Value>& args) {
    return *reinterpret_cast<APIProxy*>(
        args.Data().As<v8::External>()->Value());
  }

  wasm::ErrorThrower& thrower_;
  Isolate* isolate_;
  Handle<WasmInstanceObject> evaluator_, debuggee_;
};
}  // namespace

Maybe<std::string> DebugEvaluateImpl(
    Vector<const byte> snippet, Handle<WasmInstanceObject> debuggee_instance,
    WasmInterpreter::FramePtr frame, Maybe<std::string>* error_message) {
  i::Isolate* isolate = debuggee_instance->GetIsolate();
  i::HandleScope handle_scope(isolate);
  WasmEngine* engine = isolate->wasm_engine();
  i::wasm::ErrorThrower thrower(isolate, "instantiation");
  auto handleError = [error_message](wasm::ErrorThrower* thrower) {
    if (thrower->error()) {
      if (error_message) {
        *error_message = Just<std::string>(thrower->error_msg());
      }
      return true;
    }
    return false;
  };

  // Create module object
  i::wasm::ModuleWireBytes bytes(snippet);
  i::wasm::WasmFeatures features = i::wasm::WasmFeatures::FromIsolate(isolate);
  auto maybe_module = engine->SyncCompile(isolate, features, &thrower, bytes);
  if (handleError(&thrower)) return Nothing<std::string>();
  i::Handle<i::WasmModuleObject> module_obj = maybe_module.ToHandleChecked();

  // Set up imports
  APIProxy proxy(isolate, &thrower);
  Handle<JSObject> imports_obj = proxy.createImports();

  // Instantiate Module
  auto maybe_instance =
      engine->SyncInstantiate(isolate, &thrower, module_obj, imports_obj,
                              i::MaybeHandle<i::JSArrayBuffer>());
  if (handleError(&thrower)) return Nothing<std::string>();
  i::Handle<i::WasmInstanceObject> instance_obj =
      maybe_instance.ToHandleChecked();
  proxy.setInstances(instance_obj, debuggee_instance);

  i::Handle<i::JSObject> exports_obj(instance_obj->exports_object(), isolate);
  auto maybe_entry_point = i::Object::GetProperty(
      isolate, exports_obj, v8_str(isolate, "wasm_format"));
  if (maybe_entry_point.is_null()) {
    if (error_message) {
      *error_message = Just<std::string>("Missing export: \"wasm_format\"");
    }
    return Nothing<std::string>();
  }
  auto entry_point = i::Handle<i::WasmExportedFunction>::cast(
      maybe_entry_point.ToHandleChecked());
  // TODO(pfaffe) verify sig and export type

  Handle<WasmDebugInfo> debug_info =
      WasmInstanceObject::GetOrCreateDebugInfo(instance_obj);
  Handle<Code> wasm_entry =
      WasmDebugInfo::GetCWasmEntry(debug_info, entry_point->sig());
  CWasmArgumentsPacker packer(0);
  Execution::CallWasm(isolate, wasm_entry, entry_point->GetWasmCallTarget(),
                      instance_obj, packer.argv());
  if (handleError(&thrower)) return Nothing<std::string>();
  size_t offset = packer.Pop<uint32_t>();  // TODO(pfaffe) catch negatives?

  std::string result;
  auto* heap = instance_obj->memory_start() + offset;
  for (; offset < instance_obj->memory_size(); ++offset, ++heap) {
    if (*heap == 0) return Just(result);
    result.push_back(*heap);
  }

  if (error_message) {
    *error_message = Nothing<std::string>();
  }
  return Nothing<std::string>();
}

MaybeHandle<String> DebugEvaluate(Vector<const byte> snippet,
                                  Handle<WasmInstanceObject> debuggee_instance,
                                  WasmInterpreter::FramePtr frame,
                                  Maybe<std::string>* error_message) {
  auto result = DebugEvaluateImpl(snippet, debuggee_instance, std::move(frame),
                                  error_message);
  if (result.IsNothing()) return {};
  return v8_str(debuggee_instance->GetIsolate(), result.ToChecked().c_str());
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
