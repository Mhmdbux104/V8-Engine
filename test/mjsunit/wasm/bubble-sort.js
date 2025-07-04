// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestBubbleSort() {
  let builder = new WasmModuleBuilder();

  let array = builder.addArray(kWasmI32, true);
  let array_ref = wasmRefType(array);

  builder.addFunction("arrayCreate", makeSig([], [array_ref]))
    .addBody([
        kExprI32Const, 5,
        kExprI32Const, 2,
        kExprI32Const, 4,
        kExprI32Const, 1,
        kExprI32Const, 3,
        kGCPrefix, kExprArrayNewFixed, array, 5
    ])
    .exportFunc();

  builder.addFunction("arrayGet", makeSig([array_ref, kWasmI32], [kWasmI32]))
  .addBody([
    kExprLocalGet, 0,
    kExprLocalGet, 1,
    kGCPrefix, kExprArrayGet, array
  ])
  .exportFunc();

  const i = 1;
  const j = 2;

  builder.addFunction("arraySort", makeSig([array_ref], []))
  .addLocals(kWasmI32, 5) // i, j, j + 1, array values at j, j + 1
  .addBody([
    kExprLocalGet, 0,
    kGCPrefix, kExprArrayLen,
    kExprLocalSet, i,

    kExprLoop, kWasmVoid,
      kExprLocalGet, i,
      kExprI32Const, 0,
      kExprI32LeU,
      kExprBrIf, 1,

      kExprI32Const, 0,
      kExprLocalSet, j,

      kExprBlock, kWasmVoid,
        kExprLoop, kWasmVoid,
          kExprLocalGet, j,
          kExprLocalGet, i,
          kExprI32Const, 1,
          kExprI32Sub,
          kExprI32GeU, // cmp j, i - 1
          kExprBrIf, 1,

          kExprLocalGet, j,
          kExprI32Const, 1,
          kExprI32Add,
          kExprLocalSet, 3,

          kExprLocalGet, 0,
          kExprLocalGet, 3,
          kGCPrefix, kExprArrayGet, array,
          kExprLocalTee, 5,

          kExprLocalGet, 0,
          kExprLocalGet, j,
          kGCPrefix, kExprArrayGet, array,
          kExprLocalTee, 4,

          kExprI32LtS,

          kExprIf, kWasmVoid,
            // swap
            kExprLocalGet, 0,
            kExprLocalGet, j,
            kExprLocalGet, 5,
            kGCPrefix, kExprArraySet, array,

            kExprLocalGet, 0,
            kExprLocalGet, 3,
            kExprLocalGet, 4,
            kGCPrefix, kExprArraySet, array,
          kExprEnd,

          // increment j
          kExprLocalGet, 3,
          kExprLocalSet, j,

          kExprBr, 0,
        kExprEnd,
      kExprEnd,

      // decrement i
      kExprLocalGet, i,
      kExprI32Const, 1,
      kExprI32Sub,
      kExprLocalSet, i,

      kExprBr, 0,
    kExprEnd
  ])
  .exportFunc();

  let instance = builder.instantiate({});
  const { arrayCreate, arrayGet, arraySort } = instance.exports;

  let arr = arrayCreate();

  assertEquals(5, arrayGet(arr, 0));
  assertEquals(2, arrayGet(arr, 1));
  assertEquals(4, arrayGet(arr, 2));
  assertEquals(1, arrayGet(arr, 3));
  assertEquals(3, arrayGet(arr, 4));

  arraySort(arr);

  for (let i = 0; i < 5; ++i) {
    assertEquals(i + 1, arrayGet(arr, i));
  }
})();
