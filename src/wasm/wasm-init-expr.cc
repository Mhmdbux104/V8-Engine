// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-init-expr.h"

#include "src/wasm/wasm-features.h"
#include "src/wasm/wasm-module.h"

namespace v8 {
namespace internal {
namespace wasm {

ValueType WasmInitExpr::type(const WasmModule* module,
                             const WasmFeatures& enabled_features) const {
  switch (kind()) {
    case WasmInitExpr::kNone:
      return kWasmBottom;
    case WasmInitExpr::kGlobalGet:
      return immediate().index < module->globals.size()
                 ? module->globals[immediate().index].type
                 : kWasmBottom;
    case WasmInitExpr::kI32Const:
      return kWasmI32;
    case WasmInitExpr::kI64Const:
      return kWasmI64;
    case WasmInitExpr::kF32Const:
      return kWasmF32;
    case WasmInitExpr::kF64Const:
      return kWasmF64;
    case WasmInitExpr::kS128Const:
      return kWasmS128;
    case WasmInitExpr::kRefFuncConst: {
      uint32_t heap_type = enabled_features.has_typed_funcref()
                               ? module->functions[immediate().index].sig_index
                               : HeapType::kFunc;
      return ValueType::Ref(heap_type, kNonNullable);
    }
    case WasmInitExpr::kRefNullConst:
      return ValueType::Ref(immediate().heap_type, kNullable);
    case WasmInitExpr::kRttCanon: {
      return ValueType::Rtt(immediate().heap_type, 0);
    }
    case WasmInitExpr::kRttSub:
    case WasmInitExpr::kRttFreshSub: {
      ValueType operand_type = operand()->type(module, enabled_features);
      if (operand_type.is_rtt()) {
        if (operand_type.has_depth()) {
          return ValueType::Rtt(immediate().heap_type,
                                operand_type.depth() + 1);
        } else {
          return ValueType::Rtt(immediate().heap_type);
        }
      } else {
        return kWasmBottom;
      }
    }
  }
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
