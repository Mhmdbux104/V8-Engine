// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-liftoff --no-wasm-lazy-compilation
// Flags: --turboshaft-wasm --turboshaft-future --enable-testing-opcode-in-wasm

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

(function S8x16UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI8x16Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI8x16Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x10, 0x01, 0x11, 0x02, 0x12, 0x03, 0x13,
    0x04, 0x14, 0x05, 0x15, 0x06, 0x16, 0x07, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x16
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x8
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x4
    0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // third step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x2
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // final step of reduction
    kSimdPrefix, kExprI8x16ExtractLaneS, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(8, wasm.add_reduce(0, 1));
  assertEquals(16, wasm.add_reduce(1, 1));
  assertEquals(-16, wasm.add_reduce(1, 29));
})();

(function U8x16UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI8x16Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI8x16Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x10, 0x01, 0x11, 0x02, 0x12, 0x03, 0x13,
    0x04, 0x14, 0x05, 0x15, 0x06, 0x16, 0x07, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x16
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x8
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x4
    0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // third step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x2
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    kSimdPrefix, kExprI8x16Add,                       // final step of reduction
    kSimdPrefix, kExprI8x16ExtractLaneU, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(8, wasm.add_reduce(0, 1));
  assertEquals(16, wasm.add_reduce(1, 1));
  assertEquals(240, wasm.add_reduce(1, 29));
})();

(function S16x8UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI16x8Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI16x8Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x01, 0x10, 0x11, 0x02, 0x03, 0x12, 0x13,
    0x04, 0x5, 0x14, 0x15, 0x06, 0x07, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x8
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x4
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x2
    0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // final step of reduction
    kSimdPrefix, kExprI16x8ExtractLaneS, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(4, wasm.add_reduce(0, 1));
  assertEquals(8, wasm.add_reduce(1, 1));
  assertEquals(-4096, wasm.add_reduce(15356, 4));
})();

(function U16x8UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI16x8Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI16x8Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x01, 0x10, 0x11, 0x02, 0x03, 0x12, 0x13,
    0x04, 0x5, 0x14, 0x15, 0x06, 0x07, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x8
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x4
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 8x2
    0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // final step of reduction
    kSimdPrefix, kExprI16x8ExtractLaneU, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(4, wasm.add_reduce(0, 1));
  assertEquals(8, wasm.add_reduce(1, 1));
  assertEquals(61440, wasm.add_reduce(15356, 4));
})();

(function I32x4UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI32x4Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI32x4Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 32x4
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI32x4Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 32x2
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI32x4Add),                       // final step of reduction
    kSimdPrefix, kExprI32x4ExtractLane, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(2, wasm.add_reduce(0, 1));
  assertEquals(4, wasm.add_reduce(1, 1));
  assertEquals(-268435458, wasm.add_reduce(1, 2013265918));
})();

(function F32x4UpperToLowerReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_f_ff).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprF32x4Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprF32x4Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 32x4
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprF32x4Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 32x2
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprF32x4Add),                       // final step of reduction
    kSimdPrefix, kExprF32x4ExtractLane, 0,
  ]).exportFunc();

  builder.addFunction("add", kSig_f_ff).addBody([
    kExprLocalGet, 0,
    kExprLocalGet, 0,
    kExprF32Add,
    kExprLocalGet, 1,
    kExprLocalGet, 1,
    kExprF32Add,
    kExprF32Add,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(wasm.add(0.0, 0.1), wasm.add_reduce(0.0, 0.1));
})();

(function S8x16PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI8x16Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI8x16Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x16
    0x01, 0x00, 0x03, 0x00, 0x05, 0x00, 0x07, 0x00,
    0x09, 0x00, 0x0b, 0x00, 0x0d, 0x00, 0x0f, 0x00,
    ...SimdInstr(kExprI8x16Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x8
    0x02, 0x00, 0x0, 0x0, 0x06, 0x00, 0x00, 0x00,
    0x0a, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x4
    0x04, 0x00, 0x0, 0x0, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x2
    0x08, 0x00, 0x0, 0x0, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kSimdPrefix, kExprI8x16ExtractLaneS, 0,
  ]).exportFunc();
  const wasm = builder.instantiate().exports;
  assertEquals(8, wasm.add_reduce(0, 1));
  assertEquals(16, wasm.add_reduce(1, 1));
  assertEquals(-16, wasm.add_reduce(1, 29));
})();

(function U8x16PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI8x16Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI8x16Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x16
    0x01, 0x00, 0x03, 0x00, 0x05, 0x00, 0x07, 0x00,
    0x09, 0x00, 0x0b, 0x00, 0x0d, 0x00, 0x0f, 0x00,
    ...SimdInstr(kExprI8x16Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x8
    0x02, 0x00, 0x0, 0x0, 0x06, 0x00, 0x00, 0x00,
    0x0a, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x4
    0x04, 0x00, 0x0, 0x0, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 8x2
    0x08, 0x00, 0x0, 0x0, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI8x16Add),
    kSimdPrefix, kExprI8x16ExtractLaneU, 0,
  ]).exportFunc();
  const wasm = builder.instantiate().exports;
  assertEquals(8, wasm.add_reduce(0, 1));
  assertEquals(16, wasm.add_reduce(1, 1));
  assertEquals(240, wasm.add_reduce(1, 29));
})();

(function S16x8PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI16x8Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI16x8Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x01, 0x10, 0x11, 0x02, 0x03, 0x12, 0x13,
    0x04, 0x5, 0x14, 0x15, 0x06, 0x07, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 16x8
    0x02, 0x03, 0x00, 0x00, 0x06, 0x07, 0x00, 0x00,
    0x0a, 0x0b, 0x00, 0x00, 0x0e, 0x0f, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 16x4
    0x04, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x2
    0x08, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // final step of reduction
    kSimdPrefix, kExprI16x8ExtractLaneS, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(4, wasm.add_reduce(0, 1));
  assertEquals(8, wasm.add_reduce(1, 1));
  assertEquals(-4096, wasm.add_reduce(15356, 4));
})();

(function U16x8PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI16x8Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI16x8Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1 ... etc
    0x00, 0x01, 0x10, 0x11, 0x02, 0x03, 0x12, 0x13,
    0x04, 0x5, 0x14, 0x15, 0x06, 0x07, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 16x8
    0x02, 0x03, 0x00, 0x00, 0x06, 0x07, 0x00, 0x00,
    0x0a, 0x0b, 0x00, 0x00, 0x0e, 0x0f, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 16x4
    0x04, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // second step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // upper-to-lower 16x2
    0x08, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI16x8Add),                       // final step of reduction
    kSimdPrefix, kExprI16x8ExtractLaneU, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(4, wasm.add_reduce(0, 1));
  assertEquals(8, wasm.add_reduce(1, 1));
  assertEquals(61440, wasm.add_reduce(15356, 4));
})();

(function I32x4PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_i_ii).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI32x4Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI32x4Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 32x4
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x0d, 0x0e, 0x0f, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI32x4Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 32x2
    0x08, 0x09, 0xa, 0xb, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI32x4Add),                       // final step of reduction
    kSimdPrefix, kExprI32x4ExtractLane, 0,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(2, wasm.add_reduce(0, 1));
  assertEquals(4, wasm.add_reduce(1, 1));
  assertEquals(-268435458, wasm.add_reduce(1, 2013265918));
})();

(function F32x4PairwiseReduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_f_ff).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprF32x4Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprF32x4Splat,
    kSimdPrefix, kExprI8x16Shuffle,                   // interleave 0|1|0|1
    0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13,
    0x04, 0x5, 0x6, 0x7, 0x14, 0x15, 0x16, 0x17,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 32x4
    0x04, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x0d, 0x0e, 0x0f, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprF32x4Add),                       // first step of reduction
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // pairwise 32x2
    0x08, 0x09, 0xa, 0xb, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprF32x4Add),                       // final step of reduction
    kSimdPrefix, kExprF32x4ExtractLane, 0,
  ]).exportFunc();

  builder.addFunction("add", kSig_f_ff).addBody([
    kExprLocalGet, 0,
    kExprLocalGet, 1,
    kExprF32Add,
    kExprLocalGet, 0,
    kExprLocalGet, 1,
    kExprF32Add,
    kExprF32Add,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(wasm.add(0.0, 0.1), wasm.add_reduce(0.0, 0.1));
})();


(function I64x2Reduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_l_ll).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprI64x2Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprI64x2ReplaceLane, 1,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // 64x2
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprI64x2Add),                       // final step of reduction
    kSimdPrefix, kExprI64x2ExtractLane, 0,
  ]).exportFunc();
  const wasm = builder.instantiate().exports;
  assertEquals(BigInt(1), wasm.add_reduce(BigInt(0), BigInt(1)));
  assertEquals(BigInt(2), wasm.add_reduce(BigInt(1), BigInt(1)));
})();

(function F64x2Reduce() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction("add_reduce", kSig_d_dd).addLocals(kWasmS128, 3).addBody([
    kExprLocalGet, 0,
    kSimdPrefix, kExprF64x2Splat,
    kExprLocalGet, 1,
    kSimdPrefix, kExprF64x2ReplaceLane, 1,
    kExprLocalTee, 2,
    kExprLocalGet, 2,
    kExprLocalGet, 2,
    kSimdPrefix, kExprI8x16Shuffle,                   // 64x2
    0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    ...SimdInstr(kExprF64x2Add),                       // final step of reduction
    kSimdPrefix, kExprF64x2ExtractLane, 0,
  ]).exportFunc();

  builder.addFunction("add", kSig_d_dd).addBody([
    kExprLocalGet, 0,
    kExprLocalGet, 1,
    kExprF64Add,
  ]).exportFunc();

  const wasm = builder.instantiate().exports;
  assertEquals(wasm.add(0.0, 0.1), wasm.add_reduce(0.0, 0.1));
})();
