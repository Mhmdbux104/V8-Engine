// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef WASM_FUZZER_COMMON_H_
#define WASM_FUZZER_COMMON_H_

#include <stddef.h>
#include <stdint.h>

#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-interpreter.h"
#include "src/wasm/wasm-module-builder.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace fuzzer {

int FuzzWasmSection(SectionCode section, const uint8_t* data, size_t size);

// Do all steps of {InterpretAndExecuteModule}, but compile the module once with
// Turbofan and once with Liftoff and compare the result of executing both.
void InterpretAndExecuteWireBytes(Isolate* isolate, ModuleWireBytes wire_bytes,
                                  bool require_valid);

// First instantiates and interprets function 0 within module_object if
// possible. If the interpretation finishes within kMaxSteps steps,
// module_object is instantiated again and the compiled function 0 is
// executed. Then, the module is recompiled from wire_bytes using Liftoff,
// function 0 is executed, and the result is compared against the previous
// results.
void InterpretAndExecuteModule(i::Isolate* isolate,
                               Handle<WasmModuleObject> module_object,
                               ModuleWireBytes wire_bytes);

class WasmExecutionFuzzer {
 public:
  virtual ~WasmExecutionFuzzer() {}
  void FuzzWasmModule(const uint8_t* data, size_t size,
                      bool require_valid = false);

 protected:
  virtual bool GenerateModule(Isolate* isolate, Zone* zone, const uint8_t* data,
                              size_t size, ZoneBuffer& buffer) = 0;
};

}  // namespace fuzzer
}  // namespace wasm
}  // namespace internal
}  // namespace v8
#endif  // WASM_FUZZER_COMMON_H_
