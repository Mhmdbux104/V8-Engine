// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-simd

load('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmI32], [kWasmI32]));
// Generate function 1 (out of 1).
// This function is huge because it causes some register pressure to spill
// operaonds onto the stack, catching an error case in the codegen where we
// assumed the input is always a register.
builder.addFunction(undefined, 0 /* sig */)
  .addBodyWithEnd([
      // signature: i_iii
      // body:
      kExprI32Const, 0xb8, 0xf0, 0x00,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0x00,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0xc0, 0xf1, 0x16,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kExprI32Const, 0xc0, 0xf1, 0xe2, 0xc1, 0x03,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0x00,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0xb8, 0xf0, 0xe0, 0xc1, 0x03,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kExprI32Const, 0xb8, 0xf0, 0xe0, 0xc1, 0x03,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kSimdPrefix, kExprF32x4Sqrt, 0x01,  // f32x4.sqrt
      kExprI32Const, 0xb8, 0x01,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0xb8, 0xf0, 0x02,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kExprI32Const, 0xb8, 0xf0, 0xe0, 0x01,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kExprI32Const, 0x38,  // i32.const
      kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
      kSimdPrefix, kExprF64x2Eq,  // f64x2.eq
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprI32x4GtS,  // i32x4.gt_s
      kSimdPrefix, kExprS1x8AnyTrue, 0x01,  // s1x8.any_true
      kExprEnd,  // end @93
      ]);
builder.addExport('main', 0);
const instance = builder.instantiate();
print(instance.exports.main(1, 2, 3));
