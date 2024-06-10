// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
let array = builder.addArray(kWasmI64, true);

builder.addFunction("main", makeSig([], [kWasmAnyRef])).exportFunc()
    .addLocals(wasmRefNullType(array), 1)
    .addBody([
      ...wasmI32Const(0x7fffffe),
      kGCPrefix, kExprArrayNewDefault, array,
      kExprLocalTee, 0,
      ...wasmI32Const(268435454),
      kExprI64Const, 42,
      kGCPrefix, kExprArraySet, array,
      kExprLocalGet, 0,
    ]);

const instance = builder.instantiate();
assertThrows(() => instance.exports.main(), WebAssembly.RuntimeError,
            "array element access out of bounds");
