// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_SUBTYPING_H_
#define V8_WASM_WASM_SUBTYPING_H_

#include "src/wasm/value-type.h"
#include "src/wasm/wasm-module.h"

namespace v8 {
namespace internal {
namespace wasm {

bool IsSubTypeOf(ValueType subtype, ValueType supertype,
                 const WasmModule* module);

ValueType CommonSubType(ValueType a, ValueType b, const WasmModule* module);

bool StructSubtype(uint32_t subtype_index, uint32_t supertype_index,
                   const WasmModule* module);

bool ArraySubtype(uint32_t subtype_index, uint32_t supertype_index,
                  const WasmModule* module);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_SUBTYPING_H_
