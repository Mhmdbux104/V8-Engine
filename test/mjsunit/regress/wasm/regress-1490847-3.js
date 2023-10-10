// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-staging --experimental-wasm-gc
// Flags: --experimental-wasm-relaxed-simd

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
builder.addStruct([makeField(kWasmExternRef, true), makeField(kWasmEqRef, false)]);
builder.startRecGroup();
builder.addArray(kWasmF64, true);
builder.endRecGroup();
builder.addArray(wasmRefNullType(2), true);
builder.addArray(kWasmF32, true);
builder.startRecGroup();
builder.addArray(kWasmAnyRef, true);
builder.endRecGroup();
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmI32], [kWasmI32]));
builder.addType(makeSig([kWasmI64], []));
builder.addType(makeSig([
  wasmRefType(1),
  wasmRefNullType(0),
  wasmRefType(5),
  kWasmS128,
  wasmRefNullType(kWasmArrayRef),
  wasmRefType(kWasmExternRef),
  kWasmF64,
  kWasmI64,
  wasmRefType(4),
  wasmRefNullType(kWasmStructRef),
  kWasmI32,
  kWasmI32
], []));
builder.addType(makeSig([], []));
builder.addMemory(16, 32);
builder.addTable(kWasmFuncRef, 1, 1, undefined)
builder.addActiveElementSegment(0, wasmI32Const(0), [[kExprRefFunc, 0, ]], kWasmFuncRef);
builder.addTag(makeSig([kWasmI64], []));
builder.addTag(makeSig([wasmRefType(1), wasmRefNullType(0), wasmRefType(5), kWasmS128, wasmRefNullType(kWasmArrayRef), wasmRefType(kWasmExternRef), kWasmF64, kWasmI64, wasmRefType(4), wasmRefNullType(kWasmStructRef), kWasmI32, kWasmI32], []));
builder.addTag(makeSig([], []));
// Generate function 1 (out of 1).
builder.addFunction(undefined, 5 /* sig */)
  .addLocals(wasmRefType(kWasmExternRef), 1).addLocals(wasmRefType(4), 1).addLocals(kWasmFuncRef, 1).addLocals(wasmRefNullType(kWasmNullExternRef), 1)
  .addBodyWithEnd([
// signature: i_iii
// body:
kExprRefNull, 0x6a,  // ref.null
kGCPrefix, kExprExternConvertAny,  // extern.convert_any
kExprRefAsNonNull,  // ref.as_non_null
kExprLocalSet, 0x03,  // local.set
kExprF64Const, 0x25, 0x6b, 0xfb, 0xf5, 0xa0, 0x44, 0x7d, 0x43,  // f64.const
kNumericPrefix, kExprI32UConvertSatF64,  // i32.trunc_sat_f64_u
kExprI32Const, 0xec, 0xcd, 0xaf, 0xe6, 0x7d,  // i32.const
kExprI32Const, 0xd8, 0xae, 0xa0, 0xc2, 0x7e,  // i32.const
kAtomicPrefix, kExprI32AtomicSub, 0x01, 0xb2, 0xf7, 0x01,  // i32.atomic.rmw.sub
kExprI32Shl,  // i32.shl
kExprI32Const, 0x89, 0xd9, 0x83, 0xef, 0x7b,  // i32.const
kExprI64LoadMem8U, 0x00, 0xde, 0xd3, 0x02,  // i64.load8_u
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kSimdPrefix, kExprI64x2UConvertI32x4Low, 0x01,  // i64x2.extend_low_i32x4_u
kSimdPrefix, kExprI8x16ExtractLaneS, 0x05,  // i8x16.extract_lane_s
kExprI64Const, 0xd2, 0xdc, 0x8d, 0xbd, 0xd6, 0xbc, 0xa5, 0xbd, 0x57,  // i64.const
kExprI32Const, 0x90, 0xd1, 0x81, 0x01,  // i32.const
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kSimdPrefix, kExprS128Store16Lane, 0x00, 0xf1, 0x01, 0x00,  // v128.store16_lane
kAtomicPrefix, kExprI64AtomicExchange, 0x02, 0xf4, 0xc4, 0x01,  // i64.atomic.rmw.xchg
kExprI64LtS,  // i64.lt_s
kAtomicPrefix, kExprI32AtomicExchange8U, 0x00, 0xcd, 0xf8, 0x03,  // i32.atomic.rmw8.xchg_u
kExprI32Const, 0xc4, 0xaa, 0xef, 0xd5, 0x06,  // i32.const
kExprI32LoadMem8U, 0x00, 0xd2, 0xdf, 0x01,  // i32.load8_u
kExprI32Const, 0x95, 0x8e, 0xd8, 0x89, 0x03,  // i32.const
kExprI32Const, 0xe5, 0xc9, 0x84, 0x80, 0x02,  // i32.const
kExprCallFunction, 0x00,  // call function #0: i_iii
kExprF32SConvertI32,  // f32.convert_i32_s
kExprTry, 0x7d,  // try @133 f32
  kExprF32Const, 0xb1, 0x31, 0xea, 0xaf,  // f32.const
kExprCatch, 0x00,  // catch @140
  kExprF32SConvertI64,  // f32.convert_i64_s
  kExprRefNull, 0x00,  // ref.null
  kExprRefNull, 0x6f,  // ref.null
  kGCPrefix, kExprStructSet, 0x00, 0x00,  // struct.set
kExprCatch, 0x01,  // catch @151
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprF32Const, 0xb9, 0xf6, 0xaa, 0x2e,  // f32.const
kExprCatchAll,  // catch_all @170
  kExprF32Const, 0x3a, 0x92, 0x36, 0x1e,  // f32.const
  kExprEnd,  // end @176
kExprF32Floor,  // f32.floor
kExprF32Lt,  // f32.lt
kSimdPrefix, kExprS128Load32x2S, 0x00, 0xba, 0xb0, 0x01,  // v128.load32x2_s
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kSimdPrefix, kExprI64x2Ne, 0x01,  // i64x2.ne
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kExprI32Const, 0xfb, 0x85, 0x91, 0xb4, 0x01,  // i32.const
kAtomicPrefix, kExprI32AtomicLoad, 0x01, 0xd9, 0x28,  // i32.atomic.load
kSimdPrefix, kExprS128Load64Zero, 0x03, 0xc4, 0xb0, 0x03,  // v128.load64_zero
kSimdPrefix, kExprF32x4Div, 0x01,  // f32x4.div
kSimdPrefix, kExprI64x2GtS, 0x01,  // i64x2.gt_s
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kExprI64Const, 0x81, 0x97, 0x8d, 0x8c, 0xf5, 0xbd, 0xa7, 0xb3, 0xd7, 0x00,  // i64.const
kSimdPrefix, kExprI64x2ReplaceLane, 0x00,  // i64x2.replace_lane
kExprI32Const, 0x86, 0xaa, 0xbb, 0xb4, 0x07,  // i32.const
kGCPrefix, kExprRefI31,  // ref.i31
kGCPrefix, kExprI31GetU,  // i31.get_u
kSimdPrefix, kExprS128LoadMem, 0x02, 0xf8, 0x85, 0x03,  // v128.load
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kExprI32Const, 0x00,  // i32.const
kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
kSimdPrefix, kExprI16x8Eq,  // i16x8.eq
kSimdPrefix, kExprF32x4Gt,  // f32x4.gt
kSimdPrefix, kExprI8x16Abs,  // i8x16.abs
kSimdPrefix, kExprI32x4UConvertF32x4, 0x01,  // i32x4.trunc_sat_f32x4_u
kSimdPrefix, kExprI32x4SConvertF32x4, 0x01,  // i32x4.trunc_sat_f32x4_s
kSimdPrefix, kExprI8x16MaxS,  // i8x16.max_s
kSimdPrefix, kExprI32x4UConvertF32x4, 0x01,  // i32x4.trunc_sat_f32x4_u
kSimdPrefix, kExprF64x2Eq,  // f64x2.eq
kSimdPrefix, kExprF64x2Floor,  // f64x2.floor
kExprTry, 0x7d,  // try @282 f32
  kExprI32Const, 0x00,  // i32.const
  kSimdPrefix, kExprI8x16Splat,  // i8x16.splat
  kSimdPrefix, kExprV128AnyTrue,  // v128.any_true
  kExprI32Const, 0xde, 0xf0, 0xb1, 0x69,  // i32.const
  kExprI32DivU,  // i32.div_u
  kGCPrefix, kExprRefI31,  // ref.i31
  kExprDrop,  // drop
  kExprI64Const, 0xce, 0xc2, 0xde, 0xb6, 0xf5, 0xda, 0xf5, 0xdf, 0xac, 0x7f,  // i64.const
  kExprI32Const, 0xe7, 0xf1, 0xce, 0xcb, 0x78,  // i32.const
  kExprI32Const, 0xde, 0xa5, 0xa8, 0x92, 0x7e,  // i32.const
  kAtomicPrefix, kExprI32AtomicStore8U, 0x00, 0xb9, 0xc0, 0x02,  // i32.atomic.store8
  kExprI32Const, 0xa5, 0xf1, 0xd0, 0x07,  // i32.const
  kExprI64Const, 0x85, 0xb6, 0x9a, 0xf2, 0x83, 0xc2, 0x91, 0x86, 0xc4, 0x00,  // i64.const
  kAtomicPrefix, kExprI64AtomicOr, 0x02, 0x87, 0x01,  // i64.atomic.rmw.or
  kExprI32Const, 0x85, 0xf2, 0xcf, 0x97, 0x78,  // i32.const
  kExprSelect,  // select
  kExprI64Const, 0x9a, 0xbd, 0xe7, 0xf5, 0xed, 0x87, 0xbb, 0xca, 0x4f,  // i64.const
  kExprI64GeU,  // i64.ge_u
  kExprTry, 0x7f,  // try @367 i32
    kExprI32Const, 0x9b, 0xb4, 0xc0, 0xa2, 0x03,  // i32.const
    kExprI32Const, 0xa9, 0x93, 0xb7, 0xb3, 0x7d,  // i32.const
    kExprI32Const, 0x90, 0x83, 0xb7, 0x96, 0x07,  // i32.const
    kAtomicPrefix, kExprI32AtomicCompareExchange16U, 0x00, 0xab, 0x4d,  // i32.atomic.rmw16.cmpxchg_u
    kExprI32Const, 0xf2, 0x89, 0xa7, 0xe7, 0x7b,  // i32.const
    kExprI32Const, 0x85, 0x83, 0xf3, 0xe6, 0x7c,  // i32.const
    kAtomicPrefix, kExprI32AtomicAdd, 0x01, 0xc7, 0xfc, 0x01,  // i32.atomic.rmw.add
    kSimdPrefix, kExprS128Load8x8U, 0x02, 0x96, 0xe1, 0x02,  // v128.load8x8_u
    kSimdPrefix, kExprI16x8AllTrue, 0x01,  // i16x8.all_true
    kExprI32LoadMem16U, 0x01, 0xe2, 0xf2, 0x02,  // i32.load16_u
    kExprI32DivU,  // i32.div_u
    kExprI32Const, 0xb1, 0x93, 0xea, 0x06,  // i32.const
    kExprI32Const, 0xe3, 0xef, 0xe6, 0xe6, 0x02,  // i32.const
    kExprI32Const, 0x8b, 0xb8, 0xa9, 0xdb, 0x05,  // i32.const
    kExprSelect,  // select
    kExprI32Const, 0xa3, 0xea, 0xf6, 0xe7, 0x7e,  // i32.const
    kExprI32Const, 0x92, 0xb5, 0xc8, 0xb2, 0x7f,  // i32.const
    kExprI32LtU,  // i32.lt_u
    kAtomicPrefix, kExprI32AtomicAnd16U, 0x01, 0xf3, 0xce, 0x01,  // i32.atomic.rmw16.and_u
    kExprI32Rol,  // i32.rotl
  kExprCatch, 0x00,  // catch @463
    kExprI32ConvertI64,  // i32.wrap_i64
  kExprCatchAll,  // catch_all @466
    kExprI32Const, 0xad, 0x9d, 0xa4, 0xd6, 0x03,  // i32.const
    kExprEnd,  // end @473
  kExprI32Ror,  // i32.rotr
  kExprI32Const, 0xf9, 0x92, 0x9e, 0xef, 0x06,  // i32.const
  kExprI32Const, 0xe1, 0xdd, 0x9b, 0x9e, 0x03,  // i32.const
  kExprRefNull, 0x05,  // ref.null
  kExprReturnCallRef, 0x05,  // return_call_ref
kExprCatch, 0x00,  // catch @491
  kExprF32SConvertI64,  // f32.convert_i64_s
kExprCatch, 0x01,  // catch @494
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprDrop,  // drop
  kExprF32Const, 0x41, 0x34, 0x0b, 0xd3,  // f32.const
  kExprEnd,  // end @513
kSimdPrefix, kExprF32x4ReplaceLane, 0x00,  // f32x4.replace_lane
kSimdPrefix, kExprI32x4BitMask, 0x01,  // i32x4.bitmask
kAtomicPrefix, kExprI32AtomicSub16U, 0x00, 0xe5, 0xcc, 0x03,  // i32.atomic.rmw16.sub_u
kExprI32Const, 0x14,  // i32.const
kExprI32RemS,  // i32.rem_s
kGCPrefix, kExprArrayNewDefault, 0x04,  // array.new_default
kExprLocalSet, 0x04,  // local.set
kExprI32Const, 0xfc, 0x9e, 0xd8, 0xa4, 0x7e,  // i32.const
kExprEnd,  // end @540
]);
builder.addExport('main', 0);
const instance = builder.instantiate();
try {
  print(instance.exports.main(1, 2, 3));
} catch (e) {  print('caught exception', e);}
