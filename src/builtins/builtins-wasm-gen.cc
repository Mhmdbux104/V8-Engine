// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/code-stub-assembler.h"
#include "src/objects-inl.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {

typedef compiler::Node Node;

TF_BUILTIN(WasmLoadInstanceFromExportedFunction, CodeStubAssembler) {
  Node* const exported_function = Parameter(Descriptor::kExportedFunction);

  // Load the instance via [[Get]](#wasm_instance_symbol, exported_function).
  // The symbol is guaranteed to exist as an own data property on the given
  // function, because this is only called on {WasmExportedFunction} instances.
  CSA_ASSERT(this, IsJSFunction(exported_function));
  VARIABLE(var_value, MachineRepresentation::kTagged);
  Label if_found_value(this), unreachable(this, Label::kDeferred);
  TryGetOwnProperty(NoContextConstant(), exported_function, exported_function,
                    LoadMap(exported_function),
                    LoadInstanceType(exported_function),
                    HeapConstant(factory()->wasm_instance_symbol()),
                    &if_found_value, &var_value, &unreachable, &unreachable);

  BIND(&if_found_value);
  Return(var_value.value());

  BIND(&unreachable);
  Unreachable();
}

TF_BUILTIN(WasmStackGuard, CodeStubAssembler) {
  TailCallRuntime(Runtime::kWasmStackGuard, NoContextConstant());
}

#define DECLARE_ENUM(name)                                                    \
  TF_BUILTIN(ThrowWasm##name, CodeStubAssembler) {                            \
    int message_id = wasm::WasmOpcodes::TrapReasonToMessageId(wasm::k##name); \
    TailCallRuntime(Runtime::kThrowWasmError, NoContextConstant(),            \
                    SmiConstant(message_id));                                 \
  }
FOREACH_WASM_TRAPREASON(DECLARE_ENUM)
#undef DECLARE_ENUM

}  // namespace internal
}  // namespace v8
