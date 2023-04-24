// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc

d8.file.execute('../../mjsunit/wasm/wasm-module-builder.js');

(function() {
  // Dummy benchmark to guarantee reasonable measurements.
  new BenchmarkSuite('Dummy', [5], [
    new Benchmark('dummy', false, false, 0, function() {})
  ]);

  // Compile and instantiate wasm.
  let builder = new WasmModuleBuilder();
  let struct = builder.addStruct([
    makeField(kWasmI32, true),
  ]);
  let array = builder.addArray(wasmRefNullType(struct), true);

  builder.addFunction('createStruct',
      makeSig([kWasmI32], [kWasmExternRef]))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprStructNew, struct,
      kGCPrefix, kExprExternExternalize,
    ])
    .exportFunc();

  builder.addFunction('createArray',
    makeSig([kWasmI32], [kWasmExternRef]))
  .addBody([
    kExprLocalGet, 0,
    kGCPrefix, kExprArrayNewDefault, array,
    kGCPrefix, kExprExternExternalize,
  ])
  .exportFunc();

  builder.addFunction('arraySet', makeSig([kWasmExternRef, kWasmI32, kWasmExternRef], []))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprExternInternalize,
      kGCPrefix, kExprRefCastNull, array,
      kExprLocalGet, 1,
      kExprLocalGet, 2,
      kGCPrefix, kExprExternInternalize,
      kGCPrefix, kExprRefCast, struct,
      kGCPrefix, kExprArraySet, array,
    ])
    .exportFunc();

  builder.addFunction('arrayLen', makeSig([kWasmExternRef], [kWasmI32]))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprExternInternalize,
      kGCPrefix, kExprRefCastNull, array,
      kGCPrefix, kExprArrayLen,
    ])
    .exportFunc();

  builder.addFunction('arrayAt',
                      makeSig([kWasmExternRef, kWasmI32], [kWasmExternRef]))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprExternInternalize,
      kGCPrefix, kExprRefCastNull, array,
      kExprLocalGet, 1,
      kGCPrefix, kExprArrayGet, array,
      kGCPrefix, kExprExternExternalize,
    ])
    .exportFunc();

  builder.addFunction('getField', makeSig([kWasmExternRef], [kWasmI32]))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprExternInternalize,
      kGCPrefix, kExprRefCast, struct,
      kGCPrefix, kExprStructGet, struct, 0,
    ])
    .exportFunc();

  let instance = builder.instantiate({});
  let wasm = instance.exports;

  let structSize = 10;
  let wasmStructs = [];
  for (let i = 1; i <= structSize; ++i) {
    wasmStructs.push(wasm.createStruct(i));
  }

  let arraySize = 10_000;
  let wasmArray = wasm.createArray(arraySize);
  for (let i = 0; i < arraySize; ++i) {
    wasm.arraySet(wasmArray, i, wasmStructs[i%structSize]);
  }

  assertEquals(0, arraySize % structSize);
  // sum = 1 + 2 + ... + structSize
  let sum = structSize * (structSize + 1) / 2;
  let expected = sum * (arraySize / structSize);

  let benchmarks = [
    ["WasmJSInlining", (function WasmJsInlining() {
      let result = 0;
      for (let i = 0; i < wasm.arrayLen(wasmArray); ++i) {
        result += wasm.getField(wasm.arrayAt(wasmArray, i));
      }
      assertEquals(expected, result);
    })]
  ];


  for (let [name, fct] of benchmarks) {
    new BenchmarkSuite(name, [5], [new Benchmark(name, false, false, 0, fct)]);
  }
})();
