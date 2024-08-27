// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This tests that when speculatively inlining tail calls, we make sure to
// re-load cached fields from the instance in the different arms.

// Flags: --allow-natives-syntax
// Flags: --turboshaft-wasm
// Flags: --wasm-inlining-ignore-call-counts
// For the subtest involving `return_call_indirect`.
// Flags: --wasm-inlining-call-indirect
// We enable explicit bounds checks so that memory accesses load the memory
// size from the `InstanceCache`.
// Flags: --wasm-enforce-bounds-checks

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

function Test(callType, whatToInline) {
  console.log(`Test: ${callType}, ${whatToInline}`);

  const builder = new WasmModuleBuilder();

  let sig_index = builder.addType(kSig_v_v);
  let mem_index = builder.addMemory(0);

  let mutateInstanceField = builder.addFunction(undefined, kSig_v_v).addBody([
    ...wasmI32Const(1),
    kExprMemoryGrow, mem_index,
    kExprDrop,
  ]);
  let noMutateInstanceField = builder.addFunction(undefined, kSig_v_v).addBody([
    kExprNop,
  ]);

  let table = builder.addTable(kWasmFuncRef, 2, 2);
  builder.addActiveElementSegment(table.index, wasmI32Const(0), [
    [kExprRefFunc, mutateInstanceField.index],
    [kExprRefFunc, noMutateInstanceField.index],
  ], kWasmFuncRef);
  const kMutateInstanceFieldTableIndex = 0;
  const kNoMutateInstanceFieldTableIndex = 1;

  let body = [kExprLocalGet, /* parameter */ 0];
  if (callType === 'return_call_ref') {
    body.push(kExprTableGet, table.index,
      kGCPrefix, kExprRefCast, sig_index,
      kExprReturnCallRef, sig_index);
  } else if (callType === 'return_call_indirect') {
    body.push(kExprCallIndirect, sig_index, table.index);
  }
  let inlinedInBetween = builder.addFunction(undefined, kSig_v_i).addBody(body);

  builder.addFunction("main", kSig_i_i).addBody([
    kExprLocalGet, 0,

    kExprCallFunction, inlinedInBetween.index,

    // Uses the mutable `memory_size_` field from the `InstanceCache` due to
    // --wasm-enforce-bounds-checks.
    ...wasmI32Const(42),
    kExprI32LoadMem, mem_index, /* no alignment hint */ 0,
  ]).exportFunc();

  const instance = builder.instantiate({});
  // 1. Collect feedback with the version we want to be inlined.
  if (whatToInline === "inline_memory_grow") {
    assertEquals(instance.exports.main(kMutateInstanceFieldTableIndex), 0);
  } else if (whatToInline === "inline_nop") {
    assertTraps(kTrapMemOutOfBounds, () =>
      instance.exports.main(kNoMutateInstanceFieldTableIndex));
  }
  // 2. Compile optimized code, transitively inline (confirm with --trace-wasm-inlining).
  %WasmTierUpFunction(instance.exports.main);
  // 3. Run Turboshaft compiled version, but now run the slowpath.
  if (whatToInline === "inline_memory_grow") {
    assertEquals(instance.exports.main(kNoMutateInstanceFieldTableIndex), 0);
  } else if (whatToInline === "inline_nop") {
    assertEquals(instance.exports.main(kMutateInstanceFieldTableIndex), 0);
  }
}

Test("return_call_ref", "inline_memory_grow");
Test("return_call_ref", "inline_nop");
Test("return_call_indirect", "inline_memory_grow");
Test("return_call_indirect", "inline_nop");
