// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_H_
#define V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_H_

#include <memory>

#include "src/objects/heap-object.h"
#include "src/objects/struct.h"
#include "src/wasm/wasm-value.h"

// Has to be the last include (doesn't have include guards)
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {
namespace wasm {
class InterpreterHandle;
}  // namespace wasm

#include "torque-generated/src/wasm/interpreter/wasm-interpreter-objects-tq.inc"

struct WasmInterpreterStackEntry {
  int function_index;
  int byte_offset;
};

class WasmInterpreterObject
    : public TorqueGeneratedWasmInterpreterObject<WasmInterpreterObject,
                                                  Struct> {
 public:
  NEVER_READ_ONLY_SPACE
  DECL_ACCESSORS(wasm_instance, Tagged<WasmInstanceObject>)
  DECL_ACCESSORS(interpreter_handle, Tagged<Object>)

  DECL_CAST(WasmInterpreterObject)

  using BodyDescriptor = StructBodyDescriptor;

  static Handle<WasmInterpreterObject> New(Handle<WasmInstanceObject>);

  // Execute the specified function in the interpreter. Read arguments from the
  // {argument_values} vector and write to {return_values} on regular exit.
  // The frame_pointer will be used to identify the new activation of the
  // interpreter for unwinding and frame inspection.
  // Returns true if exited regularly, false if a trap occurred. In the latter
  // case, a pending exception will have been set on the isolate.
  static bool RunInterpreter(
      Isolate* isolate, Address frame_pointer,
      Handle<WasmInstanceObject> instance, int func_index,
      const std::vector<wasm::WasmValue>& argument_values,
      std::vector<wasm::WasmValue>& return_values);
  static bool RunInterpreter(Isolate* isolate, Address frame_pointer,
                             Handle<WasmInstanceObject> instance,
                             int func_index, uint8_t* interpreter_sp);

  // Get the stack of the wasm interpreter as pairs of {function index, byte
  // offset}. The list is ordered bottom-to-top, i.e. caller before callee.
  std::vector<WasmInterpreterStackEntry> GetInterpretedStack(
      Address frame_pointer);

  // Get the function index for the index-th frame in the Activation identified
  // by a given frame_pointer.
  int GetFunctionIndex(Address frame_pointer, int index) const;

  TQ_OBJECT_CONSTRUCTORS(WasmInterpreterObject)
};

namespace wasm {
V8_EXPORT_PRIVATE InterpreterHandle* GetInterpreterHandle(
    Isolate* isolate, Handle<WasmInterpreterObject> interpreter_object);
V8_EXPORT_PRIVATE InterpreterHandle* GetOrCreateInterpreterHandle(
    Isolate* isolate, Handle<WasmInterpreterObject> interpreter_object);
}  // namespace wasm

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_H_
