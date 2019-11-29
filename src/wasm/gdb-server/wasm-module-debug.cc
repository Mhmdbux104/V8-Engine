// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/gdb-server/wasm-module-debug.h"

#include "src/api/api-inl.h"
#include "src/api/api.h"
#include "src/execution/frames-inl.h"
#include "src/execution/frames.h"
#include "src/objects/script.h"
#include "src/wasm/wasm-interpreter.h"
#include "src/wasm/wasm-value.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace gdb_server {

WasmModuleDebug::WasmModuleDebug(v8::Isolate* isolate,
                                 Local<debug::WasmScript> wasm_script) {
  DCHECK_EQ(Script::TYPE_WASM, Utils::OpenHandle(*wasm_script)->type());

  isolate_ = isolate;
  wasm_script_ = Global<debug::WasmScript>(isolate, wasm_script);
}

std::string WasmModuleDebug::GetModuleName() const {
  v8::Local<debug::WasmScript> wasm_script = wasm_script_.Get(isolate_);
  v8::Local<v8::String> name;
  std::string module_name;
  if (wasm_script->Name().ToLocal(&name)) {
    module_name = *(v8::String::Utf8Value(isolate_, name));
  }
  return module_name;
}

Handle<WasmInstanceObject> WasmModuleDebug::GetWasmInstance() {
  v8::Local<debug::WasmScript> wasm_script = wasm_script_.Get(isolate_);
  Handle<Script> script = Utils::OpenHandle(*wasm_script);

  // Only uses the first instance of this module.
  Handle<WeakArrayList> weak_instance_list(script->wasm_weak_instance_list(),
                                           GetIsolate());
  if (weak_instance_list->length() > 0) {
    MaybeObject maybe_instance = weak_instance_list->Get(0);
    if (maybe_instance->IsWeak()) {
      Handle<WasmInstanceObject> instance(
          WasmInstanceObject::cast(maybe_instance->GetHeapObjectAssumeWeak()),
          GetIsolate());
      return instance;
    }
  }
  return Handle<WasmInstanceObject>::null();
}

bool WasmModuleDebug::GetWasmGlobal(uint32_t index, uint64_t* value) {
  DisallowHeapAllocation no_gc;
  Handle<WasmInstanceObject> instance = GetWasmInstance();
  if (!instance.is_null()) {
    Handle<WasmModuleObject> module_object(instance->module_object(),
                                           GetIsolate());
    const wasm::WasmModule* module = module_object->module();
    if (index < module->globals.size()) {
      wasm::WasmValue wasm_value =
          WasmInstanceObject::GetGlobalValue(instance, module->globals[index]);
      return WasmValueToUint64(wasm_value, value);
    }
  }
  return false;
}

bool WasmModuleDebug::GetWasmLocal(uint32_t interpreter_frame_index,
                                   uint32_t index, uint64_t* value) {
  DisallowHeapAllocation no_gc;
  HandleScope handles(GetIsolate());
  StackTraceFrameIterator frame_it(GetIsolate());
  auto summary = FrameSummary::GetBottom(frame_it.frame()).AsWasmInterpreted();
  Handle<WasmInstanceObject> instance = summary.wasm_instance();

  auto frame = instance->debug_info().GetInterpretedFrame(
      frame_it.frame()->fp(), interpreter_frame_index);
  if (static_cast<uint32_t>(frame->GetLocalCount()) > index) {
    wasm::WasmValue wasm_value = frame->GetLocalValue(index);
    return WasmValueToUint64(wasm_value, value);
  }
  return false;
}

uint32_t WasmModuleDebug::GetWasmMemory(uint32_t offset, uint8_t* buffer,
                                        uint32_t size) {
  DisallowHeapAllocation no_gc;
  uint32_t bytes_read = 0;
  Handle<WasmInstanceObject> instance = GetWasmInstance();
  if (!instance.is_null()) {
    uint8_t* mem_start = instance->memory_start();
    size_t mem_size = instance->memory_size();
    if (static_cast<uint64_t>(offset) + size <= mem_size) {
      memcpy(buffer, mem_start + offset, size);
      bytes_read = size;
    } else if (offset < mem_size) {
      bytes_read = static_cast<uint32_t>(mem_size) - offset;
      memcpy(buffer, mem_start + offset, bytes_read);
    }
  }
  return bytes_read;
}

uint32_t WasmModuleDebug::GetWasmModuleBytes(wasm_addr_t wasm_addr,
                                             uint8_t* buffer, uint32_t size) {
  DisallowHeapAllocation no_gc;
  uint32_t bytes_read = 0;
  Handle<WasmInstanceObject> instance = GetWasmInstance();
  if (!instance.is_null()) {
    Handle<WasmModuleObject> module_object(instance->module_object(),
                                           GetIsolate());
    wasm::NativeModule* native_module = module_object->native_module();
    const wasm::ModuleWireBytes wire_bytes(native_module->wire_bytes());
    uint32_t offset = wasm_addr.Offset();
    if (offset < wire_bytes.length()) {
      uint32_t module_size = static_cast<uint32_t>(wire_bytes.length());
      bytes_read = module_size - offset >= size ? size : module_size - offset;
      memcpy(buffer, wire_bytes.start() + offset, bytes_read);
    }
  }
  return bytes_read;
}

bool WasmModuleDebug::AddBreakpoint(uint32_t offset, int* breakpoint_id) {
  v8::Local<debug::WasmScript> wasm_script = wasm_script_.Get(isolate_);
  Handle<Script> script = Utils::OpenHandle(*wasm_script);
  Handle<String> condition = GetIsolate()->factory()->empty_string();
  int breakpoint_address = static_cast<int>(offset);
  return GetIsolate()->debug()->SetBreakPointForScript(
      script, condition, &breakpoint_address, breakpoint_id);
}

bool WasmModuleDebug::RemoveBreakpoint(uint32_t offset, int breakpoint_id) {
  v8::Local<debug::WasmScript> wasm_script = wasm_script_.Get(isolate_);
  Handle<Script> script = Utils::OpenHandle(*wasm_script);
  Handle<BreakPoint> breakpoint = GetIsolate()->factory()->NewBreakPoint(
      breakpoint_id, GetIsolate()->factory()->empty_string());
  return WasmScript::ClearBreakPoint(script, static_cast<int>(offset),
                                     breakpoint);
}

// TODO(paolosev): Supports all possible types.
// static
bool WasmModuleDebug::WasmValueToUint64(const wasm::WasmValue& wasm_value,
                                        uint64_t* value) {
  switch (wasm_value.type()) {
    case wasm::kWasmI32:
      *value = wasm_value.to_i32();
      return true;
    case wasm::kWasmI64:
      *value = wasm_value.to_i64();
      return true;
    case wasm::kWasmF32:  // TODO(paolosev)
      *value = wasm_value.to_f32();
      return true;
    case wasm::kWasmF64:  // TODO(paolosev)
      *value = wasm_value.to_f64();
      return true;
    case wasm::kWasmS128:
    case wasm::kWasmAnyRef:
    default:
      // Not supported    // TODO(paolosev)
      return false;
  }
}

}  // namespace gdb_server
}  // namespace wasm
}  // namespace internal
}  // namespace v8
