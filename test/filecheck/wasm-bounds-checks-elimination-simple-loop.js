// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-bounds-checks-elimination
// Flags: --trace-wasm-bounds-checks-elimination
// Flags: --allow-natives-syntax

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test bounds check elimination for simple loop patterns where start and end
// are constants.
(function testSimpleLoopBoundsChecksElimination() {
  print("Testing bounds checks elimination in a simple loop");

  const builder = new WasmModuleBuilder();
  builder.addMemory64(1, undefined); // 64KB memory

  // Function that iterates over a known range
  builder.addFunction('sum_array', kSig_i_v)
      .addLocals(kWasmI32, 4) // local 2: index, local 3: sum
      .addBody([
          // Initialize from to 0
          kExprI32Const, 0,
          kExprLocalSet, 0,

          // Initialize to to 1000
           ...wasmI32Const(1000),
          kExprLocalSet, 1,

          // Initialize sum to 0
          kExprI32Const, 0,
          kExprLocalSet, 3,

          // Initialize index to start parameter
          kExprLocalGet, 0,
          kExprLocalSet, 2,

          // Loop
          kExprBlock, kWasmVoid,
            kExprLoop, kWasmVoid,
              // Check if index >= end
              kExprLocalGet, 2,
              kExprLocalGet, 1,
              kExprI32GeU,
              kExprBrIf, 1,

              // Load value at index and add to sum
              kExprLocalGet, 3,
              kExprLocalGet, 2,
              kExprI64SConvertI32,
              kExprI32LoadMem, 0, 0,
              kExprI32Add,
              kExprLocalSet, 3,

              // Increment index by 4 (int32 size)
              kExprLocalGet, 2,
              kExprI32Const, 4,
              kExprI32Add,
              kExprLocalSet, 2,

              kExprBr, 0,
            kExprEnd,
          kExprEnd,

          // Return sum
          kExprLocalGet, 3,
      ])
      .exportFunc();

  const module = builder.instantiate();

  // Tier up to enable optimizations
  // CHECK: Eliminate bounds checking at TrapIf at {{.*}}
  %WasmTierUpFunction(module.exports.sum_array);
  assertEquals(0, module.exports.sum_array());
})();
