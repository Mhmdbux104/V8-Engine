// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-debug-evaluate.h"

#include <algorithm>

#include "src/api/api-inl.h"
#include "src/codegen/machine-type.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-arguments.h"
#include "src/wasm/wasm-constants.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-result.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace {
static Handle<String> v8_str(Isolate* isolate, const char* str) {
  return isolate->factory()->NewStringFromAsciiChecked(str);
}

template <typename T>
static ValueType ValueTypeFor() {
#define TEST_VALUE_TYPE(WasmT, MachineT)   \
  if (std::is_same<T, MachineT>().value) { \
    return WasmT;                          \
  }
  FOREACH_WASMVALUE_CTYPES(TEST_VALUE_TYPE);
#undef TEST_VALUE_TYPE
  return ValueType::kWasmBottom;
}

template <typename ReturnT, typename... ParamsT>
static bool CheckSignature(const FunctionSig* sig, ErrorThrower* thrower) {
  if (sig->return_count() != 1 && !std::is_void<ReturnT>().value) {
    thrower->CompileError("Missing return type");
    return false;
  }

  if (sig->return_count() == 1) {
    ValueType return_type = ValueTypeFor<ReturnT>();
    if (sig->GetReturn(0) != return_type) {
      thrower->CompileError("Invalid return type. Got %s, expected %s",
                            ValueTypes::TypeName(sig->GetReturn(0)),
                            ValueTypes::TypeName(return_type));
      return false;
    }
  }

  if (sig->parameter_count() != sizeof...(ParamsT)) {
    thrower->CompileError("Invalid number of arguments. Expected %zu, got %zu",
                          sig->parameter_count(), sizeof...(ParamsT));
    return false;
  }
  std::array<ValueType, sizeof...(ParamsT)> param_types{
      {ValueTypeFor<ParamsT>()...}};
  for (size_t p = 0; p < sig->parameter_count(); ++p) {
    if (sig->GetParam(p) != param_types[p]) {
      thrower->CompileError("Invalid return type. Got %s, expected %s",
                            ValueTypes::TypeName(sig->GetParam(p)),
                            ValueTypes::TypeName(param_types[p]));
      return false;
    }
  }
  return true;
}

static bool CheckRangeOverflow(uint32_t offset, uint32_t size,
                               wasm::ErrorThrower* thrower) {
  if (size > std::numeric_limits<uint32_t>::max() - offset) {
    thrower->RuntimeError("Overflowing memory range\n");
    return true;
  }
  return false;
}

static bool CheckRangeOutOfBounds(uint32_t offset, uint32_t size,
                                  size_t allocation_size,
                                  wasm::ErrorThrower* thrower) {
  if (offset + size > allocation_size) {
    thrower->RuntimeError("Illegal access to out-of-bounds memory");
    return true;
  }
  return false;
}

class DebugEvaluatorProxy {
 public:
  DebugEvaluatorProxy(Isolate* isolate, wasm::ErrorThrower* thrower)
      : thrower_(thrower), isolate_(isolate) {}

  static void GetMemoryTrampoline(
      const v8::FunctionCallbackInfo<v8::Value>& args) {
    auto& proxy = GetProxy(args);

    auto offset = proxy.GetArgAsUInt32(args, 0);
    if (offset.IsNothing()) return;
    auto size = proxy.GetArgAsUInt32(args, 1);
    if (size.IsNothing()) return;
    auto result = proxy.GetArgAsUInt32(args, 2);
    if (result.IsNothing()) return;

    proxy.GetMemory(offset.ToChecked(), size.ToChecked(), result.ToChecked());
    // FIXME trap on error
  }

  void GetMemory(uint32_t offset, uint32_t size, uint32_t result) {
    // Check all overflows
    if (CheckRangeOverflow(offset, size, thrower_) ||
        CheckRangeOverflow(result, size, thrower_) ||
        CheckRangeOutOfBounds(result, size, debuggee_->memory_size(),
                              thrower_) ||
        CheckRangeOutOfBounds(offset, size, evaluator_->memory_size(),
                              thrower_)) {
      return;
    }

    std::memcpy(&evaluator_->memory_start()[result],
                &debuggee_->memory_start()[offset], size);
  }

  template <typename CallableT>
  Handle<JSReceiver> InstallCallback(CallableT callback) {
    v8::Isolate* api_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
    auto context = api_isolate->GetCurrentContext();
    std::string data;
    v8::Local<v8::Function> func =
        v8::Function::New(context, callback,
                          v8::External::New(api_isolate, this))
            .ToLocalChecked();

    return Utils::OpenHandle(*func);
  }

  Handle<JSObject> CreateImports() {
    Handle<JSObject> imports_obj =
        isolate_->factory()->NewJSObject(isolate_->object_function());
    Handle<JSObject> import_module_obj =
        isolate_->factory()->NewJSObject(isolate_->object_function());
    Object::SetProperty(isolate_, imports_obj, v8_str(isolate_, ""),
                        import_module_obj)
        .Assert();

    Object::SetProperty(
        isolate_, import_module_obj, v8_str(isolate_, "__getMemory"),
        InstallCallback(DebugEvaluatorProxy::GetMemoryTrampoline))
        .Assert();
    return imports_obj;
  }

  void SetInstances(Handle<WasmInstanceObject> evaluator,
                    Handle<WasmInstanceObject> debuggee) {
    evaluator_ = evaluator;
    debuggee_ = debuggee;
  }

 private:
  Maybe<uint32_t> GetArgAsUInt32(
      const v8::FunctionCallbackInfo<v8::Value>& args, int index) {
    v8::Isolate* api_isolate = reinterpret_cast<v8::Isolate*>(isolate_);
    v8::Local<v8::Value> source = args[index];
    double number;
    if (!source->NumberValue(api_isolate->GetCurrentContext()).To(&number)) {
      thrower_->TypeError("Argument %d must be a number", index);
      return Nothing<uint32_t>();
    }
    uint32_t result = DoubleToUint32(number);
    DCHECK_EQ(result, number);
    return Just(result);
  }

  static DebugEvaluatorProxy& GetProxy(
      const v8::FunctionCallbackInfo<v8::Value>& args) {
    return *reinterpret_cast<DebugEvaluatorProxy*>(
        args.Data().As<v8::External>()->Value());
  }

  wasm::ErrorThrower* thrower_;
  Isolate* isolate_;
  Handle<WasmInstanceObject> evaluator_;
  Handle<WasmInstanceObject> debuggee_;
};

static bool VerifyEvaluatorInterface(const WasmModule* raw_module,
                                     const ModuleWireBytes& bytes,
                                     ErrorThrower* thrower) {
  for (auto& F : raw_module->functions) {
    WireBytesRef name_ref =
        raw_module->function_names.Lookup(bytes, F.func_index);
    std::string name(bytes.start() + name_ref.offset(),
                     bytes.start() + name_ref.end_offset());
    if (F.exported && name == "wasm_format") {
      if (!CheckSignature<int32_t>(F.sig, thrower)) return false;
    } else if (F.imported) {
      if (name == "__getMemory") {
        if (!CheckSignature<void, int32_t, int32_t, int32_t>(F.sig, thrower)) {
          return false;
        }
      }
    }
  }
  return true;
}
}  // namespace

Maybe<std::string> DebugEvaluateImpl(
    Vector<const byte> snippet, Handle<WasmInstanceObject> debuggee_instance,
    WasmInterpreter::FramePtr frame, Maybe<std::string>* error_message) {
  Isolate* isolate = debuggee_instance->GetIsolate();
  HandleScope handle_scope(isolate);
  WasmEngine* engine = isolate->wasm_engine();
  wasm::ErrorThrower thrower(isolate, "wasm debug evaluate");

  // Create module object
  wasm::ModuleWireBytes bytes(snippet);
  wasm::WasmFeatures features = wasm::WasmFeatures::FromIsolate(isolate);
  Handle<WasmModuleObject> evaluator_module;
  if (!engine->SyncCompile(isolate, features, &thrower, bytes)
           .ToHandle(&evaluator_module)) {
    DCHECK(thrower.error());  // There must have been an error
    if (error_message) *error_message = Just<std::string>(thrower.error_msg());
    return Nothing<std::string>();
  }

  // Verify interface
  const WasmModule* raw_module = evaluator_module->module();
  if (!VerifyEvaluatorInterface(raw_module, bytes, &thrower)) {
    if (error_message) *error_message = Just<std::string>(thrower.error_msg());
    return Nothing<std::string>();
  }

  // Set up imports
  DebugEvaluatorProxy proxy(isolate, &thrower);
  Handle<JSObject> imports = proxy.CreateImports();

  // Instantiate Module
  Handle<WasmInstanceObject> evaluator_instance;
  if (!engine->SyncInstantiate(isolate, &thrower, evaluator_module, imports, {})
           .ToHandle(&evaluator_instance)) {
    DCHECK(thrower.error());  // There must have been an error
    if (error_message) *error_message = Just<std::string>(thrower.error_msg());
    return Nothing<std::string>();
  }

  proxy.SetInstances(evaluator_instance, debuggee_instance);

  Handle<JSObject> exports_obj(evaluator_instance->exports_object(), isolate);
  Handle<Object> entry_point_obj;
  if (!Object::GetProperty(isolate, exports_obj, v8_str(isolate, "wasm_format"))
           .ToHandle(&entry_point_obj)) {
    DCHECK(thrower.error());  // There must have been an error
    if (error_message) {
      *error_message = Just<std::string>("Missing export: \"wasm_format\"");
    }
    return Nothing<std::string>();
  }
  auto entry_point = Handle<WasmExportedFunction>::cast(entry_point_obj);
  // TODO(pfaffe) verify sig and export type

  Handle<WasmDebugInfo> debug_info =
      WasmInstanceObject::GetOrCreateDebugInfo(evaluator_instance);
  Handle<Code> wasm_entry =
      WasmDebugInfo::GetCWasmEntry(debug_info, entry_point->sig());
  CWasmArgumentsPacker packer(4 /* uint32_t return value, no parameters */);
  Execution::CallWasm(isolate, wasm_entry, entry_point->GetWasmCallTarget(),
                      evaluator_instance, packer.argv());
  if (thrower.error()) {
    if (error_message) *error_message = Just<std::string>(thrower.error_msg());
    return Nothing<std::string>();
  }

  uint32_t offset = packer.Pop<uint32_t>();
  if (CheckRangeOverflow(*evaluator_instance->memory_start(), offset,
                         &thrower)) {
    DCHECK(thrower.error());  // There must have been an error
    if (error_message) *error_message = Just<std::string>(thrower.error_msg());
    return Nothing<std::string>();
  }

  // Copy the zero-terminated string result but don't overflow
  std::string result;
  auto* heap = evaluator_instance->memory_start() + offset;
  for (; offset < evaluator_instance->memory_size(); ++offset, ++heap) {
    if (*heap == 0) return Just(result);
    result.push_back(*heap);
  }

  if (error_message) *error_message = Nothing<std::string>();
  return Nothing<std::string>();
}

MaybeHandle<String> DebugEvaluate(Vector<const byte> snippet,
                                  Handle<WasmInstanceObject> debuggee_instance,
                                  WasmInterpreter::FramePtr frame,
                                  Maybe<std::string>* error_message) {
  Maybe<std::string> result = DebugEvaluateImpl(
      snippet, debuggee_instance, std::move(frame), error_message);
  if (result.IsNothing()) return {};
  std::string result_str = result.ToChecked();
  return v8_str(debuggee_instance->GetIsolate(), result_str.c_str());
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
