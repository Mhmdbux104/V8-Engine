// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-bounds-checks-elimination
// Flags: --trace-wasm-bounds-checks-elimination
// Flags: --allow-natives-syntax

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test bounds check elimination for nested loop patterns
(function testNestedLoopBoundsElimination() {
  print("Testing nested loop bounds elimination...");

  const builder = new WasmModuleBuilder();
  builder.addMemory64(1, undefined); // 64KB memory

  // Function that iterates over a known range
  builder.addFunction('sum_array', kSig_i_i)
    .addLocals(kWasmI32, 2) // arg 0: end, local 1: index, local 2: sum
    .addBody([
      // Initialize sum to 0
      kExprI32Const, 0,
      kExprLocalSet, 2,

      // Initialize index to 0
      kExprI32Const, 0,
      kExprLocalSet, 1,

      // Loop
      kExprBlock, kWasmVoid,
        kExprLoop, kWasmVoid,
          // Check if index >= end
          kExprLocalGet, 1,
          kExprLocalGet, 0,
          kExprI32GeU,
          kExprBrIf, 1,

          // Load value at index and add to sum
          kExprLocalGet, 2,
          kExprLocalGet, 1,
          kExprI64SConvertI32,
          kExprI32LoadMem, 0, 0,
          kExprI32Add,
          kExprLocalSet, 2,

          // Increment index by 4 (int32 size)
          kExprLocalGet, 1,
          kExprI32Const, 4,
          kExprI32Add,
          kExprLocalSet, 1,

          kExprBr, 0,
        kExprEnd,
      kExprEnd,

      // Return sum
      kExprLocalGet, 2,
    ])
    .exportFunc();

  const module = builder.instantiate();

  // Tier up to enable optimizations
  // CHECK: Eliminate bounds checking at TrapIf at {{.*}}
  %WasmTierUpFunction(module.exports.sum_array);

  assertEquals(0, module.exports.sum_array(1000));
})();
