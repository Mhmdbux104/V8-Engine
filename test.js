// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-staging

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmI32], [kWasmI32]));
builder.addType(makeSig([kWasmF32, kWasmI64, kWasmF64, kWasmF32, kWasmI32, kWasmF64, kWasmI64, kWasmI64, kWasmF64, kWasmF32, kWasmI32, wasmRefType(kWasmFuncRef), kWasmI32, kWasmF32, wasmRefType(0)], []));
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmF32, kWasmI32], []));
builder.addType(makeSig([kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32], []));
builder.addType(makeSig([], []));
builder.addMemory(0, 32);
builder.addMemory(0, 32);
builder.addMemory(0, 32);
builder.addMemory(0, 32);
builder.addTable(kWasmFuncRef, 1, 1, undefined);
builder.addActiveElementSegment(0, wasmI32Const(0), [[kExprRefFunc, 0, ]], kWasmFuncRef);
builder.addTag(makeSig([kWasmF32, kWasmI64, kWasmF64, kWasmF32, kWasmI32, kWasmF64, kWasmI64, kWasmI64, kWasmF64, kWasmF32, kWasmI32, wasmRefType(kWasmFuncRef), kWasmI32, kWasmF32, wasmRefType(0)], []));
builder.addTag(makeSig([kWasmI32, kWasmI32, kWasmF32, kWasmI32], []));
builder.addTag(makeSig([kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32], []));
builder.addTag(makeSig([], []));
// Generate function 1 (out of 1).
builder.addFunction(undefined, 0 /* sig */)
  .addLocals(kWasmI64, 1).addLocals(wasmRefType(0), 1).addLocals(wasmRefType(kWasmFuncRef), 1).addLocals(kWasmI64, 1).addLocals(wasmRefType(kWasmFuncRef), 1).addLocals(kWasmF64, 1).addLocals(kWasmI32, 1)
  .addBodyWithEnd([
// signature: i_iii
// body:
kExprRefFunc, 0x00,  // ref.func
kExprLocalSet, 0x04,  // local.set
kExprRefNull, 0x00,  // ref.null
kGCPrefix, kExprRefCastNull, 0x00,  // ref.cast null
kGCPrefix, kExprRefCast, 0x70,  // ref.cast
kExprLocalSet, 0x05,  // local.set
kExprRefNull, 0x70,  // ref.null
kGCPrefix, kExprRefCastNull, 0x00,  // ref.cast null
kExprRefAsNonNull,  // ref.as_non_null
kExprLocalSet, 0x07,  // local.set
kExprF32Const, 0xa0, 0xa1, 0x49, 0x2f,  // f32.const
kExprF64Const, 0xe8, 0x2a, 0x33, 0x91, 0x05, 0x4e, 0x32, 0x9e,  // f64.const
kNumericPrefix, kExprI32SConvertSatF64,  // i32.trunc_sat_f64_s
kExprF64Const, 0xaa, 0xfe, 0xf1, 0x98, 0xff, 0x59, 0xc2, 0x73,  // f64.const
kNumericPrefix, kExprI32UConvertSatF64,  // i32.trunc_sat_f64_u
kExprI32Const, 0x0f,  // i32.const
kExprI32Const, 0xe3, 0x85, 0x01,  // i32.const
kAtomicPrefix, kExprI32AtomicAdd, 0x02, 0x2b,  // i32.atomic.rmw.add
kExprI32Const, 0x00,  // i32.const
kExprI32Const, 0xca, 0xd6, 0xd4, 0xed, 0x01,  // i32.const
kExprI32Const, 0xf6, 0x0e,  // i32.const
kExprI32Const, 0xe0, 0x8e, 0xb2, 0x0f,  // i32.const
kExprI32Const, 0x00,  // i32.const
kExprCallIndirect, 0x00, 0x00,  // call_indirect sig #0: i_iii
kExprNop,  // nop
kExprI32Ior,  // i32.or
kExprI32RemU,  // i32.rem_u
kAtomicPrefix, kExprI32AtomicSub, 0x02, 0x80, 0xb2, 0x01,  // i32.atomic.rmw.sub
kExprMemoryGrow, 0x00,  // memory.grow
kAtomicPrefix, kExprI32AtomicAnd8U, 0x00, 0xe8, 0x88, 0x03,  // i32.atomic.rmw8.and_u
kExprI32LoadMem, 0x40, 0x00, 0xa7, 0x0b,  // i32.load
kExprF64Const, 0x95, 0xa0, 0xed, 0x07, 0x88, 0x1c, 0x12, 0x8d,  // f64.const
kNumericPrefix, kExprI32UConvertSatF64,  // i32.trunc_sat_f64_u
kExprF64Const, 0xb3, 0x02, 0x59, 0x02, 0x97, 0x11, 0x02, 0x2b,  // f64.const
kNumericPrefix, kExprI32SConvertSatF64,  // i32.trunc_sat_f64_s
kAtomicPrefix, kExprI32AtomicLoad8U, 0x40, 0x00, 0xb2, 0x27,  // i32.atomic.load8_u
kExprI32Ror,  // i32.rotr
kExprI32Const, 0x0c,  // i32.const
kExprI32Const, 0xfb, 0xaa, 0xa6, 0x0b,  // i32.const
kExprI32LoadMem16S, 0x41, 0x00, 0x0a,  // i32.load16_s
kExprI32Const, 0xf1, 0xe1, 0x9a, 0xe3, 0x79,  // i32.const
kExprI64Const, 0xb5, 0x82, 0x9a, 0xa6, 0xcc, 0xfd, 0xe3, 0x91, 0x2a,  // i64.const
kExprI32ConvertI64,  // i32.wrap_i64
kExprI32RemU,  // i32.rem_u
kExprI32Const, 0x08,  // i32.const
kExprLocalSet, 0x09,  // local.set
kExprLoop, 0x7f,  // loop @182 i32
  kExprLocalGet, 0x09,  // local.get
  kExprI32Const, 0x01,  // i32.const
  kExprI32Sub,  // i32.sub
  kExprLocalTee, 0x09,  // local.tee
  kExprIf, 0x40,  // if @191
    kExprBr, 0x01,  // br depth=1
    kExprEnd,  // end @195
  kExprI32Const, 0xb9, 0xdc, 0x00,  // i32.const
  kExprEnd,  // end @200
kExprI64Const, 0xc4, 0x96, 0xe5, 0x87, 0xd2, 0xef, 0x82, 0x8f, 0x11,  // i64.const
kExprI64Const, 0xab, 0xbe, 0x97, 0x95, 0xe1, 0x93, 0x89, 0xaa, 0x75,  // i64.const
kExprI64Ne,  // i64.ne
kAtomicPrefix, kExprI32AtomicSub16U, 0x01, 0xd3, 0xb8, 0x01,  // i32.atomic.rmw16.sub_u
kExprI64Const, 0xdc, 0x99, 0xe6, 0xb1, 0xb6, 0xaf, 0xd0, 0xd3, 0x5f,  // i64.const
kAtomicPrefix, kExprI64AtomicXor, 0x03, 0xb2, 0x95, 0x03,  // i64.atomic.rmw.xor
kAtomicPrefix, kExprI64AtomicOr, 0x03, 0xa5, 0xd6, 0x02,  // i64.atomic.rmw.or
kExprI64Eqz,  // i64.eqz
kAtomicPrefix, kExprI32AtomicSub, 0x02, 0xf8, 0xa9, 0x01,  // i32.atomic.rmw.sub
kExprI32Add,  // i32.add
kAtomicPrefix, kExprI32AtomicXor, 0x02, 0xc5, 0x9c, 0x02,  // i32.atomic.rmw.xor
kExprF32Const, 0x49, 0x58, 0x33, 0x83,  // f32.const
kExprF32Const, 0x82, 0x01, 0x8b, 0xa2,  // f32.const
kExprF32Ge,  // f32.ge
kAtomicPrefix, kExprI32AtomicOr16U, 0x01, 0x84, 0xe8, 0x03,  // i32.atomic.rmw16.or_u
kExprI32And,  // i32.and
kExprF32UConvertI32,  // f32.convert_i32_u
kExprF64ConvertF32,  // f64.promote_f32
kExprF64Floor,  // f64.floor
kNumericPrefix, kExprI32UConvertSatF64,  // i32.trunc_sat_f64_u
kExprI64Const, 0x93, 0xf9, 0xd8, 0x8c, 0xa4, 0xd2, 0xc6, 0xdb, 0xd1, 0x00,  // i64.const
kExprI64Const, 0xb6, 0xd5, 0xb5, 0xf6, 0xc2, 0xc1, 0xc8, 0xbb, 0xda, 0x00,  // i64.const
kExprI64Rol,  // i64.rotl
kAtomicPrefix, kExprI64AtomicSub, 0x03, 0xdc, 0xa0, 0x01,  // i64.atomic.rmw.sub
kExprF32UConvertI64,  // f32.convert_i64_u
kExprF32Ne,  // f32.ne
kExprI64Const, 0xc5, 0x89, 0xdc, 0xad, 0xdd, 0xdd, 0xe0, 0x9a, 0x16,  // i64.const
kExprBlock, 0x7e,  // block @328 i64
  kExprTry, 0x7e,  // try @330 i64
    kExprI64Const, 0x9e, 0xd8, 0xfb, 0xf5, 0xff, 0xa3, 0xf6, 0xcc, 0x35,  // i64.const
    kExprI64Const, 0xc4, 0xc4, 0xa3, 0xc3, 0xd1, 0xef, 0xc4, 0x8c, 0x98, 0x7f,  // i64.const
    kExprI64Rol,  // i64.rotl
  kExprCatch, 0x00,  // catch @354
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
    kExprDrop,  // drop
    kExprDrop,  // drop
    kExprI64SConvertF32,  // i64.trunc_f32_s
  kExprCatch, 0x01,  // catch @371
    kExprDrop,  // drop
    kExprDrop,  // drop
    kExprDrop,  // drop
    kExprI64SConvertI32,  // i64.extend_i32_s
    kExprEnd,  // end @377
  kExprEnd,  // end @378
kExprI32Const, 0xd6, 0xc7, 0xa4, 0x02,  // i32.const
kExprI32Const, 0xf6, 0x04,  // i32.const
kExprI32StoreMem, 0x40, 0x00, 0x00,  // i32.store
kExprI64LtU,  // i64.lt_u
kExprI32Const, 0x00,  // i32.const
kExprI32Const, 0x20,  // i32.const
kAtomicPrefix, kExprI32AtomicAnd16U, 0x01, 0x8d, 0xf6, 0x01,  // i32.atomic.rmw16.and_u
kExprI32Const, 0x00,  // i32.const
kExprI32Const, 0xd3, 0x3b,  // i32.const
kAtomicPrefix, kExprI32AtomicExchange8U, 0x00, 0x84, 0xe1, 0x01,  // i32.atomic.rmw8.xchg_u
kExprI32LtU,  // i32.lt_u
kExprI32Eq,  // i32.eq
kExprI32RemU,  // i32.rem_u
kExprF32ReinterpretI32,  // f32.reinterpret_i32
kExprF32Const, 0x23, 0xce, 0xd6, 0x9f,  // f32.const
kExprLoop, 0x40,  // loop @422
  kExprI32Const, 0x03,  // i32.const
  kExprI64Const, 0xbe, 0xb7, 0xdf, 0xce, 0xd9, 0x8b, 0xb4, 0xb0, 0x29,  // i64.const
  kExprI64StoreMem16, 0x40, 0x00, 0x00,  // i64.store16
  kExprEnd,  // end @440
kExprF32Const, 0xf6, 0xd0, 0xdc, 0x2e,  // f32.const
kExprI32Const, 0xc9, 0x8c, 0x3d,  // i32.const
kExprI32Const, 0xc4, 0x90, 0xff, 0x00,  // i32.const
kExprI32Ne,  // i32.ne
kExprI32Const, 0x02,  // i32.const
kExprI32Const, 0xa1, 0x01,  // i32.const
kExprCallFunction, 0x00,  // call function #0: i_iii
kExprDrop,  // drop
kExprF32Div,  // f32.div
kExprLocalGet, 0x03,  // local.get
kExprF32SConvertI64,  // f32.convert_i64_s
kExprF32Eq,  // f32.eq
kExprF32ReinterpretI32,  // f32.reinterpret_i32
kExprF32Neg,  // f32.neg
kExprF32Ge,  // f32.ge
kExprEnd,  // end @472
]);
builder.addExport('main', 0);
let kBuiltins = { builtins: ['js-string', 'text-decoder', 'text-encoder'] };
const instance = builder.instantiate({}, kBuiltins);
try {
  print(instance.exports.main(1, 2, 3));
} catch (e) {
  print('caught exception', e);
}
