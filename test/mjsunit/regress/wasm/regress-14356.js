// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-staging --experimental-wasm-gc
// Flags: --experimental-wasm-relaxed-simd

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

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
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kSimdPrefix, kExprI32x4UConvertI16x8High, 0x01,  // i32x4.extend_high_i16x8_u
kSimdPrefix, kExprS128Not,  // v128.not
kSimdPrefix, ...kExprI32x4RelaxedTruncF32x4U,  // i32x4.relaxed_trunc_f32x4_u
kSimdPrefix, kExprI32x4UConvertI16x8High, 0x01,  // i32x4.extend_high_i16x8_u
kSimdPrefix, kExprI32x4UConvertI16x8High, 0x01,  // i32x4.extend_high_i16x8_u
kSimdPrefix, kExprI64x2AllTrue, 0x01,  // i64x2.all_true
kExprEnd,  // end @22
]);
builder.addExport('main', 0);
const instance = builder.instantiate();
assertEquals(0, instance.exports.main(1, 2, 3));
