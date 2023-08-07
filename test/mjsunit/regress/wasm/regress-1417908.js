// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
let any = wasmRefNullType(kWasmAnyRef);
builder.addFunction("testFailNull", makeSig([], [kWasmAnyRef]))
.exportFunc()
.addBody([
  kExprRefNull, kAnyRefCode,
  ...wasmBrOnCast(0, any, wasmRefType(kWasmStructRef)),
  ...wasmBrOnCastFail(0, any, wasmRefNullType(kWasmStructRef)),
  ...wasmBrOnCast(0, any, wasmRefType(kWasmStructRef)),
  kExprUnreachable,
]);

builder.addFunction("testNull", makeSig([], [kWasmAnyRef]))
.exportFunc()
.addBody([
  kExprRefNull, kAnyRefCode,
  ...wasmBrOnCast(0, any, wasmRefType(kWasmStructRef)),
  ...wasmBrOnCast(0, any, wasmRefNullType(kWasmStructRef)),
  ...wasmBrOnCast(0, any, wasmRefType(kWasmStructRef)),
  kExprUnreachable,
]);

let wasm = builder.instantiate().exports;
assertTraps(kTrapUnreachable, () => wasm.testFailNull());
assertSame(null, wasm.testNull());
