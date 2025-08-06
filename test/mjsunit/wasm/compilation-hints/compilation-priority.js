// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-compilation-hints --allow-natives-syntax
// Flags: --liftoff --wasm-dynamic-tiering --wasm-tiering-budget=10
// Flags: --no-predictable

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

(function TestCompilationPriority() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();

  let add = builder.addFunction("add", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
    .exportFunc();

  let sub = builder.addFunction("sub", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Sub])
    .exportFunc();

  let mul = builder.addFunction("mul", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
    .exportFunc();

  builder.setCompilationPriority(add.index, 1, undefined);
  builder.setCompilationPriority(sub.index, 0, undefined);

  // Should compile both 'add' and 'sub' with Liftoff, but not 'mul'.
  let wasm = builder.instantiate().exports;

  assertTrue(%IsLiftoffFunction(wasm.add));
  assertTrue(%IsLiftoffFunction(wasm.sub));
  assertTrue(%IsUncompiledWasmFunction(wasm.mul));

  while (!%IsTurboFanFunction(wasm.add)) {
    assertEquals(30, wasm.add(10, 20));  // Should tier-up 'add' eventually.
  }

  assertTrue(%IsTurboFanFunction(wasm.add));
})();

(function TestCompilationAndOptimizationPriority() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();

  let add = builder.addFunction("add", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
    .exportFunc();

  let sub = builder.addFunction("sub", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Sub])
    .exportFunc();

  let mul = builder.addFunction("mul", kSig_i_ii)
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
    .exportFunc();

  builder.setCompilationPriority(add.index, 2, 1);
  builder.setCompilationPriority(sub.index, 1, 0);
  builder.setCompilationPriority(mul.index, 0, undefined);

  // Should compile 'add' and 'sub' with TurboFan, but 'mul' with Liftoff.
  let wasm = builder.instantiate().exports;

  assertTrue(%IsTurboFanFunction(wasm.add));
  assertTrue(%IsTurboFanFunction(wasm.sub));
  assertTrue(%IsLiftoffFunction(wasm.mul));
})();
