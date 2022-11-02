// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc --no-wasm-gc-structref-as-dataref

d8.file.execute('../../mjsunit/wasm/wasm-module-builder.js');

(function() {
  // Dummy benchmark to guarantee reasonable measurements.
  new BenchmarkSuite('Dummy', [5], [
    new Benchmark('dummy', false, false, 0, function() {})
  ]);

  // Compile and instantiate wasm.
  let builder = new WasmModuleBuilder();
  let structBase = builder.addStruct([makeField(kWasmI32, true)]);
  let structSuper = builder.addStruct([makeField(kWasmI32, true)], structBase);
  let structSub = builder.addStruct([makeField(kWasmI32, true)], structSuper);

  let benchmarks = [];

  let createBench = (testInst, name, staticType, actualType, targetType) => {
    let global = builder.addGlobal(staticType, false,
                    [kExprI32Const, 42, kGCPrefix, kExprStructNew, actualType]);

    builder.addFunction(name, makeSig([kWasmI32], [kWasmI32]))
    .addLocals(staticType, 1) // to_cast
    .addLocals(kWasmI32, 1) // result
    .addBody([
      // copy global to local
      kExprGlobalGet, global.index,
      kExprLocalSet, 1,

      kExprLoop, kWasmVoid,
        // if param[0] != 0
        kExprLocalGet, 0,
        kExprIf, kWasmVoid,
          // result = result + (ref.test structSub to_cast)
          kExprLocalGet, 2,
          kExprLocalGet, 1,
          kGCPrefix, testInst, targetType,
          kExprI32Add,
          kExprLocalSet, 2,
          // param[0] = param[0] - 1
          kExprLocalGet, 0,
          kExprI32Const, 1,
          kExprI32Sub,
          kExprLocalSet, 0,
          // continue
          kExprBr, 1,
        kExprEnd,
      kExprEnd,
      // return to_cast
      kExprLocalGet, 2
    ]).exportFunc();

    benchmarks.push(name);
  };

  for (let [inst, name] of [[kExprRefTest, 'refTest'], [kExprRefTestNull, 'refTestNull']]) {
    createBench(inst, `${name}`, wasmRefType(structBase), structSuper, structSuper);
    createBench(inst, `${name}Nullable`, kWasmAnyRef, structSuper, structSuper);
    createBench(inst, `${name}SubType`, wasmRefType(structBase), structSub, structSuper);
    createBench(inst, `${name}SubTypeNullable`, kWasmAnyRef, structSub, structSuper);
  }

  // Empty loop benchmark.
  builder.addFunction('emptyLoop', makeSig([kWasmI32], [kWasmI32]))
    .addLocals(kWasmI32, 1) // to_cast / dummy
    .addLocals(kWasmI32, 1) // result
    .addBody([
      // copy global to local

      kExprLoop, kWasmVoid,
        // if param[0] != 0
        kExprLocalGet, 0,
        kExprIf, kWasmVoid,
          // result = result + 1
          kExprLocalGet, 2,
          kExprI32Const, 1,
          kExprI32Add,
          kExprLocalSet, 2,
          // param[0] = param[0] - 1
          kExprLocalGet, 0,
          kExprI32Const, 1,
          kExprI32Sub,
          kExprLocalSet, 0,
          // continue
          kExprBr, 1,
        kExprEnd,
      kExprEnd,
      // return to_cast
      kExprLocalGet, 2
    ]).exportFunc();
  benchmarks.push("emptyLoop");

  let count = 1_000_000;
  let instance = builder.instantiate();
  let wasm = instance.exports;

  for (let benchName of benchmarks) {
    new BenchmarkSuite(benchName, [5], [
      new Benchmark(benchName, false, false, 0, function () { assertEquals(count, wasm[benchName](count)); }),
    ]);
  }
})();
