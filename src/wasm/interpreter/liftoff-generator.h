// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_INTERPRETER_GENERATOR_H_
#define V8_WASM_INTERPRETER_GENERATOR_H_

#include "src/wasm/interpreter/liftoff.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {

class WasmInstanceObject;

namespace wasm {

Handle<Code> GenerateOpcodeHandler(Isolate* isolate, WasmOpcode opcode,
                                   Liftoff::HandlerVariant variant);

Handle<Code> BuildWasmLiftoffEntry(Isolate* isolate,
                                   Handle<WasmInstanceObject> instance,
                                   uint32_t func_index, wasm::FunctionSig* sig);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_INTERPRETER_GENERATOR_H_
