// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

const builder = new WasmModuleBuilder();
builder.startRecGroup();
builder.addStruct([]);
builder.endRecGroup();
builder.startRecGroup();
builder.addArray(kWasmI32, true);
builder.endRecGroup();
builder.startRecGroup();
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmI32], [kWasmI32]));
builder.endRecGroup();
builder.addType(makeSig([], []));
builder.addMemory(16, 32);
builder.addTable(kWasmFuncRef, 1, 1, undefined)
builder.addActiveElementSegment(0, wasmI32Const(0), [[kExprRefFunc, 0, ]], kWasmFuncRef);
builder.addTag(makeSig([], []));
// Generate function 1 (out of 1).
builder.addFunction(undefined, 2 /* sig */)
  .addBodyWithEnd([
// signature: i_iii
// body:
kExprTry, 0x7f,  // try @1 i32
  kExprI32Const, 0xac, 0x92, 0xe1, 0x94, 0x05,  // i32.const
  kExprEnd,  // end @9
kSimdPrefix, kExprS128Load64Zero, 0x00, 0xe7, 0xe3, 0x02,  // v128.load64_zero
kSimdPrefix, kExprF64x2PromoteLowF32x4,  // f64x2.promote_low_f32x4
kSimdPrefix, kExprI16x8AllTrue, 0x01,  // i16x8.all_true
kExprEnd,  // end @21
]);
builder.addExport('main', 0);
const instance = builder.instantiate();
assertTraps(kTrapMemOutOfBounds, () => instance.exports.main(1, 2, 3));
