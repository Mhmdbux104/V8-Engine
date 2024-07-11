// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-deopt-cold-calls --allow-natives-syntax --turboshaft-wasm
// Flags: --experimental-wasm-inlining --liftoff
// Flags: --turboshaft-wasm-instruction-selection-staged --no-jit-fuzzing

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestDeoptMinimalCallDirect() {
  var builder = new WasmModuleBuilder();
  let funcRefT = builder.addType(kSig_i_ii);

  let add = builder.addFunction("add", funcRefT)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
    .exportFunc();
  let mul = builder.addFunction("mul", funcRefT)
    .addBody([
      // Make the function large enough to prevent "auto-inlining".
      kExprNop, kExprNop, kExprNop, kExprNop, kExprNop, kExprNop,
      kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
    .exportFunc();

  let mainSig =
    makeSig([kWasmI32, kWasmI32], [kWasmI32]);
  builder.addFunction("main", mainSig)
    .addBody([
      kExprLocalGet, 0,
      kExprIf, kWasmVoid,
        kExprLocalGet, 0,
        kExprLocalGet, 1,
        kExprCallFunction, mul.index,
        kExprReturn,
      kExprElse,
        kExprLocalGet, 0,
        kExprLocalGet, 1,
        kExprCallFunction, add.index,
        kExprReturn,
      kExprEnd,
      kExprUnreachable, // -.-
  ]).exportFunc();

  let wasm = builder.instantiate().exports;
  assertEquals(4, wasm.main(0, 4));
  %WasmTierUpFunction(wasm.main);
  assertEquals(4, wasm.main(0, 4));
  assertTrue(%IsTurboFanFunction(wasm.main));
  assertEquals(6, wasm.main(2, 3));
  assertFalse(%IsTurboFanFunction(wasm.main));
  assertEquals(4, wasm.main(0, 4));
  %WasmTierUpFunction(wasm.main);
  assertEquals(4, wasm.main(0, 4));
  assertEquals(6, wasm.main(2, 3));
  assertTrue(%IsTurboFanFunction(wasm.main));
})();
