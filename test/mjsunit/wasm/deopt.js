// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-deopt --allow-natives-syntax --turboshaft-wasm
// Flags: --experimental-wasm-inlining
// Flags: --turboshaft-wasm-instruction-selection-staged

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestDeoptCallRef() {
  var builder = new WasmModuleBuilder();
  let funcRefT = builder.addType(kSig_i_ii);
  let structT = builder.addStruct([makeField(kWasmI32, true)], kNoSuperType);

  builder.addFunction("add", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
    .exportFunc();
  builder.addFunction("mul", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
    .exportFunc();

  let mainSig = makeSig([kWasmI32, kWasmI32, wasmRefType(funcRefT)], [kWasmI32]);
  builder.addFunction("main", mainSig)
    .addLocals(kWasmI32, 1)
    .addBody([
      // Set the local to some value.
      // kExprI32Const, 55,
      kExprLocalGet, 0,
      kExprLocalSet, 3,

      // kExprI32Const, 1,
      // kGCPrefix, kExprStructNew, structT,
      kExprLocalGet, 0,
          // Change the stack local to make it clearer in the deoptimizer.
          // kExprI32Const, 1, kExprI32Add,
      kExprLocalGet, 1,
          // Change the stack local to make it clearer in the deoptimizer.
          // kExprI32Const, 1, kExprI32Sub,
      kExprLocalGet, 2,
      kExprCallRef, funcRefT,
      kExprLocalSet, 3,
      // This multiplies the result with 1 (no-op). The optimizing compiler
      // needs to pass the boxed 1 to Liftoff during the deopt.
      // kGCPrefix, kExprStructGet, structT, 0,
      kExprLocalGet, 3,
      // kExprI32Mul,
  ]).exportFunc();

  let wasm = builder.instantiate().exports;
  for (let i = 0; i < 2; ++i) {
    assertEquals(42, wasm.main(12, 30, wasm.add));
  }
  %WasmTierUpFunction(wasm.main);
  print("tierup");
  assertEquals(42, wasm.main(12, 30, wasm.add));
  assertTrue(%IsTurboFanFunction(wasm.main));
  print("non-deopt call succeeded, now causing deopt");
  //assertEquals(360, wasm.main(12, 30, wasm.mul));
  // TODO: Smi tagging shouldn't happen for our inputs in the deoptimizer...
  assertEquals(1440, wasm.main(12, 30, wasm.mul));
  // TODO: The turbofan variant should be replaced, not happening yet...
  // assertFalse(%IsTurboFanFunction(wasm.main));
  // print("deopt happened");
  // %WasmTierUpFunction(wasm.main);
  // assertEquals(360, wasm.main(12, 30, wasm.mul));
  // assertEquals(42, wasm.main(12, 30, wasm.add));
  // assertTrue(%IsTurboFanFunction(wasm.main));
})();
