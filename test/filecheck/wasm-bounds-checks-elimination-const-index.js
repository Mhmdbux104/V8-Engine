// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-bounds-checks-elimination
// Flags: --trace-wasm-bounds-checks-elimination
// Flags: --allow-natives-syntax

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test bounds check elimination for constant indices.
(function testConstantBoundsElimination() {
  print("Testing bounds checks elimination with constant index");

  const builder = new WasmModuleBuilder();
  builder.addMemory64(1, undefined); // 64KB memory

  // Function that loads from a known constant offset that's always in bounds
  builder.addFunction('load_constant_safe', kSig_i_v)
    .addBody([
      ...wasmI64Const(100),  // Constant index 100
      kExprI32LoadMem, 0, 0
    ])
    .exportFunc();

  // Function that loads from a constant offset that's out of bounds.
  builder.addFunction('load_constant_unsafe', kSig_i_v)
      .addBody([
        ...wasmI64Const(0x20000),  // 128KB - out of bounds for 64KB memory
        kExprI32LoadMem, 0, 0
      ])
      .exportFunc();

  const module = builder.instantiate();

  // Tier up to enable optimizations
  %WasmTierUpFunction(module.exports.load_constant_safe);
  %WasmTierUpFunction(module.exports.load_constant_unsafe);

  // Safe constant access should work
  // No TrapIf with constant index < memory size.
  assertEquals(0, module.exports.load_constant_safe());

  // CHECK: Eliminated bounds check: i32 index always < large Memory64 bound
  // CHECK: Eliminate bounds checking at TrapIf at {{.*}}
  // Unsafe constant access should still trap, due to the guard pages.
  assertTraps(kTrapMemOutOfBounds, () => module.exports.load_constant_unsafe());
})();
