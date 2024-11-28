// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --wasm-deopt --liftoff --wasm-inlining
// Flags: --no-jit-fuzzing

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestDeoptMoreFeedbackThanMaxPolymorphism() {
  var builder = new WasmModuleBuilder();
  let funcRefT = builder.addType(kSig_i_ii);

  builder.addFunction("add", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
    .exportFunc();
  builder.addFunction("mul", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
    .exportFunc();
  builder.addFunction("sub", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Sub])
    .exportFunc();
  builder.addFunction("first", funcRefT)
    .addBody([kExprLocalGet, 0])
    .exportFunc();
  builder.addFunction("second", funcRefT)
    .addBody([kExprLocalGet, 1])
    .exportFunc();
  builder.addFunction("equals", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Eq,])
    .exportFunc();

  let mainSig =
    makeSig([kWasmI32, kWasmI32, wasmRefType(funcRefT)], [kWasmI32]);
  builder.addFunction("main", mainSig)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 1,
      kExprLocalGet, 2,
      kExprCallRef, funcRefT,
  ]).exportFunc();

  let wasm1 = builder.instantiate().exports;
  // Collect polymorphic feedback for wasm1.
  assertEquals(42, wasm1.main(30, 12, wasm1.add));
  assertEquals(360, wasm1.main(30, 12, wasm1.mul));
  assertEquals(18, wasm1.main(30, 12, wasm1.sub));
  %WasmTierUpFunction(wasm1.main);
  // Trigger deopt and collect polymorphic feedback for wasm2.
  let wasm2 = builder.instantiate().exports;
  if (%IsWasmTieringPredictable()) {
    assertTrue(%IsTurboFanFunction(wasm2.main));
  }
  assertEquals(30, wasm2.main(30, 12, wasm2.first));
  if (%IsWasmTieringPredictable()) {
    assertFalse(%IsTurboFanFunction(wasm2.main));
  }
  assertEquals(12, wasm2.main(30, 12, wasm2.second));
  assertEquals(0, wasm2.main(30, 12, wasm2.equals));

  // We have 6 different call targets, so the call is megamorphic. (The
  // per-instance feedback for both instances is polymorphic.)
  %WasmTierUpFunction(wasm2.main);
  for (let wasm of [wasm1, wasm2]) {
    assertEquals(42, wasm.main(30, 12, wasm.add));
    assertEquals(360, wasm.main(30, 12, wasm.mul));
    assertEquals(18, wasm.main(30, 12, wasm.sub));
    assertEquals(30, wasm.main(30, 12, wasm.first));
    assertEquals(12, wasm.main(30, 12, wasm.second));
    assertEquals(0, wasm.main(30, 12, wasm.equals));
    if (%IsWasmTieringPredictable()) {
      assertTrue(%IsTurboFanFunction(wasm.main));
    }
  }
})();
