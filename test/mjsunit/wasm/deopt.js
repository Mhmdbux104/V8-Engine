// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-deopt --allow-natives-syntax --turboshaft-wasm
// Flags: --experimental-wasm-inlining
// Flags: --turboshaft-wasm-instruction-selection-staged

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestDeoptCallRef() {
  var builder = new WasmModuleBuilder();
  let funcRefT = builder.addType(kSig_i_i);

  builder.addFunction("id", funcRefT)
    .addBody([kExprLocalGet, 0])
    .exportFunc();
  builder.addFunction("inc", funcRefT)
    .addBody([kExprLocalGet, 0, kExprI32Const, 1, kExprI32Add])
    .exportFunc();

  let mainSig = makeSig([kWasmI32, wasmRefType(funcRefT)], [kWasmI32]);
  builder.addFunction("main", mainSig)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 1,
      kExprCallRef, funcRefT,
  ]).exportFunc();

  let wasm = builder.instantiate().exports;
  for (let i = 0; i < 10; ++i) {
    assertEquals(42, wasm.main(42, wasm.id));
  }
  %WasmTierUpFunction(wasm.main);
  print("tierup");
  assertEquals(42, wasm.main(42, wasm.id));
  assertTrue(%IsTurboFanFunction(wasm.main));
  print("non-deopt call succeeded, now causing deopt");
  assertEquals(43, wasm.main(42, wasm.inc));
  assertFalse(%IsTurboFanFunction(wasm.main));
  print("deopt happened");
  %WasmTierUpFunction(wasm.main);
  assertEquals(43, wasm.main(42, wasm.inc));
  assertTrue(%IsTurboFanFunction(wasm.main));
})();
