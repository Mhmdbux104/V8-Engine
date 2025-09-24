// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-bounds-checks-elimination
// Flags: --trace-wasm-bounds-checks-elimination
// Flags: --allow-natives-syntax

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test bounds check elimination for nested loop patterns.
(function testNestedLoopBoundsChecksElimination() {
  print("Testing bounds checks elimination for a nested loop");

  const builder = new WasmModuleBuilder();
  builder.addMemory64(1, undefined); // 64KB memory

  // Function that iterates over a known range
  builder.addFunction('sum_array', kSig_i_v)
    .addLocals(kWasmI32, 5)
    // local 0: from, local 1: to, local 2: i, local3: j, local 4: sum
    .addBody([
      // Initialize from to 0
      kExprI32Const, 0,
      kExprLocalSet, 0,

      // Initialize to to 1000
      ...wasmI32Const(1000),
      kExprLocalSet, 1,

      // Initialize sum to 0
      kExprI32Const, 0,
      kExprLocalSet, 4,

      // Initialize index i to start parameter
      kExprLocalGet, 0,
      kExprLocalSet, 2,

      // Loop j
      kExprBlock, kWasmVoid,
        kExprLoop, kWasmVoid,

          // j >= end?
          kExprLocalGet, 3,
          kExprLocalGet, 1,
          kExprI32GeU,
          kExprBrIf, 1,

          // Loop i
          kExprBlock, kWasmVoid,
            kExprLoop, kWasmVoid,
              // i >= end?
              kExprLocalGet, 2,
              kExprLocalGet, 1,
              kExprI32GeU,
              kExprBrIf, 1,

              // Load value at index i and add to sum
              kExprLocalGet, 4,
              kExprLocalGet, 2,
              kExprI64SConvertI32,
              kExprI32LoadMem, 0, 0,
              kExprI32Add,
              kExprLocalSet, 4,

              // Increment index i by 4 (int32 size)
              kExprLocalGet, 2,
              kExprI32Const, 4,
              kExprI32Add,
              kExprLocalSet, 2,

              kExprBr, 0,

            kExprEnd,
          kExprEnd,

          // Increment index j by 4 (int32 size)
          kExprLocalGet, 3,
          kExprI32Const, 4,
          kExprI32Add,
          kExprLocalSet, 3,

          kExprBr, 0,

        kExprEnd,
      kExprEnd,

      // Return sum
      kExprLocalGet, 4,
    ])
    .exportFunc();

  const module = builder.instantiate();

  // Tier up to enable optimizations
  // CHECK: Eliminate bounds checking at TrapIf at {{.*}}
  %WasmTierUpFunction(module.exports.sum_array);

  assertEquals(0, module.exports.sum_array());
})();
