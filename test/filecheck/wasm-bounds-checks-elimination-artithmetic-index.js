// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-bounds-checks-elimination
// Flags: --trace-wasm-bounds-checks-elimination
// Flags: --allow-natives-syntax

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test bounds check elimination with arithmetics on indices.
(function testBoundsChecksEliminationWithArithmeticallyCalculatedIndex() {
  print("Testing bounds checks elimination with calculated index");

  const builder = new WasmModuleBuilder();

  builder.addMemory64(1, undefined); // 64KB memory

  // Function that accesses memory with computed offset
  builder.addFunction('load_with_offset', kSig_i_v)
      .addBody([
        ...wasmI64Const(100),
        ...wasmI64Const(4),
        kExprI64Add,
        kExprI32LoadMem, 0, 0
      ])
      .exportFunc();

  const module = builder.instantiate();

  // Tier up to enable optimizations.
  // CHECK: Eliminate bounds checking at TrapIf at {{.*}}
  %WasmTierUpFunction(module.exports.load_with_offset);

  assertEquals(0, module.exports.load_with_offset());
})();
