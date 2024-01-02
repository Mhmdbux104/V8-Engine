// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_INL_H_
#define V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_INL_H_

#include "src/execution/isolate-utils-inl.h"
#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/cell.h"
#include "src/objects/heap-number.h"
#include "src/objects/objects-inl.h"
#include "src/objects/tagged-field-inl.h"
#include "src/wasm/interpreter/wasm-interpreter-objects.h"
#include "src/wasm/wasm-objects.h"

// Has to be the last include (doesn't have include guards)
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/wasm/interpreter/wasm-interpreter-objects-tq-inl.inc"

// WasmInterpreterObject
NEVER_READ_ONLY_SPACE_IMPL(WasmInterpreterObject)
CAST_ACCESSOR(WasmInterpreterObject)

TQ_OBJECT_CONSTRUCTORS_IMPL(WasmInterpreterObject)
ACCESSORS(WasmInterpreterObject, wasm_instance, Tagged<WasmInstanceObject>,
          kInstanceOffset)
ACCESSORS(WasmInterpreterObject, interpreter_handle, Tagged<Object>,
          kInterpreterHandleOffset)

#include "src/objects/object-macros-undef.h"

}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_INTERPRETER_WASM_INTERPRETER_OBJECTS_INL_H_
