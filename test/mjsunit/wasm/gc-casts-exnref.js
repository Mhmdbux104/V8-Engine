// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-exnref

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

(function RefTestExnRef() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();

  builder.addFunction('testExnRef',
      makeSig([kWasmExnRef], [kWasmI32, kWasmI32]))
    .addBody([
      kExprLocalGet, 0, kGCPrefix, kExprRefTest, kExnRefCode,
      kExprLocalGet, 0, kGCPrefix, kExprRefTest, kNullExnRefCode,
    ]).exportFunc();

  builder.addFunction('testNullExnRef',
      makeSig([kWasmExnRef], [kWasmI32, kWasmI32]))
    .addBody([
      kExprLocalGet, 0, kGCPrefix, kExprRefTestNull, kExnRefCode,
      kExprLocalGet, 0, kGCPrefix, kExprRefTestNull, kNullExnRefCode,
    ]).exportFunc();

  let instance = builder.instantiate();
  let wasm = instance.exports;
  assertEquals([0, 0], wasm.testExnRef(null));
  assertEquals([1, 0], wasm.testExnRef(undefined));
  assertEquals([1, 0], wasm.testExnRef(1));
  assertEquals([1, 0], wasm.testExnRef({}));
  assertEquals([1, 0], wasm.testExnRef(wasm.testExnRef));

  assertEquals([1, 1], wasm.testNullExnRef(null));
  assertEquals([1, 0], wasm.testNullExnRef(undefined));
  assertEquals([1, 0], wasm.testNullExnRef(1));
  assertEquals([1, 0], wasm.testNullExnRef({}));
  assertEquals([1, 0], wasm.testNullExnRef(wasm.testExnRef));
})();

(function RefCastExnRef() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();

  builder.addFunction('castToExnRef',
      makeSig([kWasmExnRef], [kWasmExnRef]))
    .addBody([kExprLocalGet, 0, kGCPrefix, kExprRefCast, kExnRefCode])
    .exportFunc();
  builder.addFunction('castToNullExnRef',
    makeSig([kWasmExnRef], [kWasmExnRef]))
  .addBody([kExprLocalGet, 0, kGCPrefix, kExprRefCast, kNullExnRefCode])
  .exportFunc();
  builder.addFunction('castNullToExnRef',
    makeSig([kWasmExnRef], [kWasmExnRef]))
  .addBody([kExprLocalGet, 0, kGCPrefix, kExprRefCastNull, kExnRefCode])
  .exportFunc();
  builder.addFunction('castNullToNullExnRef',
    makeSig([kWasmExnRef], [kWasmExnRef]))
  .addBody([kExprLocalGet, 0, kGCPrefix, kExprRefCastNull, kNullExnRefCode])
  .exportFunc();

  let instance = builder.instantiate();
  let wasm = instance.exports;

  assertTraps(kTrapIllegalCast, () => wasm.castToExnRef(null));
  assertEquals(undefined, wasm.castToExnRef(undefined));
  assertEquals(1, wasm.castToExnRef(1));
  let obj = {};
  assertSame(obj, wasm.castToExnRef(obj));
  assertSame(wasm.castToExnRef, wasm.castToExnRef(wasm.castToExnRef));

  assertTraps(kTrapIllegalCast, () => wasm.castToNullExnRef(null));
  assertTraps(kTrapIllegalCast, () => wasm.castToNullExnRef(undefined));
  assertTraps(kTrapIllegalCast, () => wasm.castToNullExnRef(1));
  assertTraps(kTrapIllegalCast, () => wasm.castToNullExnRef(obj));
  assertTraps(kTrapIllegalCast,
              () => wasm.castToNullExnRef(wasm.castToExnRef));

  assertSame(null, wasm.castNullToExnRef(null));
  assertEquals(undefined, wasm.castNullToExnRef(undefined));
  assertEquals(1, wasm.castNullToExnRef(1));
  assertSame(obj, wasm.castNullToExnRef(obj));
  assertSame(wasm.castToExnRef,
             wasm.castNullToExnRef(wasm.castToExnRef));

  assertSame(null, wasm.castNullToNullExnRef(null));
  assertTraps(kTrapIllegalCast, () => wasm.castNullToNullExnRef(undefined));
  assertTraps(kTrapIllegalCast, () => wasm.castNullToNullExnRef(1));
  assertTraps(kTrapIllegalCast, () => wasm.castNullToNullExnRef(obj));
  assertTraps(kTrapIllegalCast,
              () => wasm.castNullToNullExnRef(wasm.castToExnRef));
})();

(function BrOnCastExnRef() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();

  builder.addFunction('castToExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRef, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCast(
          0, wasmRefNullType(kWasmExnRef), wasmRefType(kWasmExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();
  builder.addFunction('castToNullExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRef, kNullExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCast(
          0, wasmRefNullType(kWasmExnRef), wasmRefType(kWasmNullExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();

  builder.addFunction('castNullToExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRefNull, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCast(0,
          wasmRefNullType(kWasmExnRef), wasmRefNullType(kWasmExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();
  builder.addFunction('castNullToNullExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRefNull, kNullExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCast(0,
          wasmRefNullType(kWasmExnRef), wasmRefNullType(kWasmNullExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();

  builder.addFunction('castFailToExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRefNull, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCastFail(0,
          wasmRefNullType(kWasmExnRef), wasmRefType(kWasmExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();
  builder.addFunction('castFailToNullExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRefNull, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCastFail(0,
          wasmRefNullType(kWasmExnRef), wasmRefType(kWasmNullExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();

  builder.addFunction('castFailNullToExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRef, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCastFail(0,
          wasmRefNullType(kWasmExnRef), wasmRefNullType(kWasmExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();
  builder.addFunction('castFailNullToNullExnRef',
    makeSig([kWasmExnRef], [kWasmI32]))
  .addBody([
    kExprBlock, kWasmRef, kExnRefCode,
      kExprLocalGet, 0,
      ...wasmBrOnCastFail(0,
          wasmRefNullType(kWasmExnRef), wasmRefNullType(kWasmNullExnRef)),
      kExprI32Const, 0,
      kExprReturn,
    kExprEnd,
    kExprDrop,
    kExprI32Const, 1,
    kExprReturn,
  ])
  .exportFunc();

  let instance = builder.instantiate();
  let wasm = instance.exports;
  let obj = {};

  assertEquals(0, wasm.castToExnRef(null));
  assertEquals(1, wasm.castToExnRef(undefined));
  assertEquals(1, wasm.castToExnRef(1));
  assertEquals(1, wasm.castToExnRef(obj));
  assertEquals(1, wasm.castToExnRef(wasm.castToExnRef));

  assertEquals(0, wasm.castToNullExnRef(null));
  assertEquals(0, wasm.castToNullExnRef(undefined));
  assertEquals(0, wasm.castToNullExnRef(1));
  assertEquals(0, wasm.castToNullExnRef(obj));
  assertEquals(0, wasm.castToNullExnRef(wasm.castToExnRef));

  assertEquals(1, wasm.castNullToExnRef(null));
  assertEquals(1, wasm.castNullToExnRef(undefined));
  assertEquals(1, wasm.castNullToExnRef(1));
  assertEquals(1, wasm.castNullToExnRef(obj));
  assertEquals(1, wasm.castNullToExnRef(wasm.castToExnRef));

  assertEquals(1, wasm.castNullToNullExnRef(null));
  assertEquals(0, wasm.castNullToNullExnRef(undefined));
  assertEquals(0, wasm.castNullToNullExnRef(1));
  assertEquals(0, wasm.castNullToNullExnRef(obj));
  assertEquals(0, wasm.castNullToNullExnRef(wasm.castToExnRef));

  assertEquals(1, wasm.castFailToExnRef(null));
  assertEquals(0, wasm.castFailToExnRef(undefined));
  assertEquals(0, wasm.castFailToExnRef(1));
  assertEquals(0, wasm.castFailToExnRef(obj));
  assertEquals(0, wasm.castFailToExnRef(wasm.castToExnRef));

  assertEquals(1, wasm.castFailToNullExnRef(null));
  assertEquals(1, wasm.castFailToNullExnRef(undefined));
  assertEquals(1, wasm.castFailToNullExnRef(1));
  assertEquals(1, wasm.castFailToNullExnRef(obj));
  assertEquals(1, wasm.castFailToNullExnRef(wasm.castToExnRef));

  assertEquals(0, wasm.castFailNullToExnRef(null));
  assertEquals(0, wasm.castFailNullToExnRef(undefined));
  assertEquals(0, wasm.castFailNullToExnRef(1));
  assertEquals(0, wasm.castFailNullToExnRef(obj));
  assertEquals(0, wasm.castFailNullToExnRef(wasm.castToExnRef));

  assertEquals(0, wasm.castFailNullToNullExnRef(null));
  assertEquals(1, wasm.castFailNullToNullExnRef(undefined));
  assertEquals(1, wasm.castFailNullToNullExnRef(1));
  assertEquals(1, wasm.castFailNullToNullExnRef(obj));
  assertEquals(1, wasm.castFailNullToNullExnRef(wasm.castToExnRef));
})();
