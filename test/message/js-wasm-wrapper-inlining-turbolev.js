// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbolev --turbolev-inline-js-wasm-wrappers --no-maglev
// Flags: --trace-turbo-inlining --trace-deopt
// Flags: --allow-natives-syntax

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');
d8.file.execute('test/mjsunit/mjsunit.js');
/*
(function testJsWasmWrapperInliningWithI32Args() {
  var builder = new WasmModuleBuilder();

  builder.addFunction("squareI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Mul])
    .exportAs("squareI32");

  let instance = builder.instantiate({});

  function callSquare(n) {
    return instance.exports.squareI32(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  callSquare(1);
  %OptimizeFunctionOnNextCall(callSquare);
  callSquare(3);

  // Convertible arguments do not trigger a deopt, but are converted to 0.
  assertEquals(0, callSquare({ x: 4 }));
  assertEquals(0, callSquare("test"));
  assertEquals(0, callSquare(undefined));

  // Non convertible arguments cause and exception.
  assertThrows(
    () => callSquare(2n), TypeError);
})();

(function testJsWasmWrapperInliningWithI64Args() {
  var builder = new WasmModuleBuilder();

  builder.addFunction("squareI64", kSig_l_l)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI64Mul])
    .exportAs("squareI64");

  let instance = builder.instantiate({});

  function callSquare(n) {
    return instance.exports.squareI64(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  callSquare(1n);
  %OptimizeFunctionOnNextCall(callSquare);
  callSquare(3n);

  // Invalid arguments cause and exception.
  assertThrows(
    () => callSquare({ x: 4 }), SyntaxError);
  assertThrows(
    () => callSquare("test"), SyntaxError);
})();

(function testJsWasmWrapperInliningWithF32Args() {
  var builder = new WasmModuleBuilder();

  builder.addFunction("squareF32", kSig_f_f)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprF32Mul])
    .exportAs("squareF32");

  let instance = builder.instantiate({});

  function callSquare(n) {
    return instance.exports.squareF32(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  callSquare(1.1);
  %OptimizeFunctionOnNextCall(callSquare);
  callSquare(3.3);

  // Convertible arguments do not trigger a deopt, but are converted to NaN.
  assertEquals(NaN, callSquare({ x: 4 }));
  assertEquals(NaN, callSquare("test"));
  assertEquals(NaN, callSquare(undefined));

  // Non convertible arguments cause an exception.
  assertThrows(
    () => callSquare(2n), TypeError);
})();

(function testJsWasmWrapperInliningWithF64Args() {
  var builder = new WasmModuleBuilder();

  builder.addFunction("squareF64", kSig_d_d)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprF64Mul])
    .exportAs("squareF64");

  let instance = builder.instantiate({});

  function callSquare(n) {
    return instance.exports.squareF64(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  callSquare(1.1);
  %OptimizeFunctionOnNextCall(callSquare);
  callSquare(3.3);

  // Convertible arguments do not trigger a deopt, but are converted to NaN.
  assertEquals(NaN, callSquare({ x: 4 }));
  assertEquals(NaN, callSquare("test"));
  assertEquals(NaN, callSquare(undefined));

  // Non convertible arguments cause an exception.
  assertThrows(
    () => callSquare(2n), TypeError);
})();

(function testJsWasmWrapperInliningWithExternRefArgs() {
  function fn() {
    return 42;
  }

  let builder = new WasmModuleBuilder();
  var kSig_r_r = makeSig([kWasmExternRef], [kWasmExternRef]);

  builder.addFunction("refTest", kSig_r_r)
    .addBody([
      kExprLocalGet, 0,
    ])
    .exportAs("refTest");

  let instance = builder.instantiate({});

  function callTest(f) {
    return instance.exports.refTest(f);
  }

  %PrepareFunctionForOptimization(callTest);
  assertEquals(fn, callTest(fn));
  %OptimizeFunctionOnNextCall(callTest);
  assertEquals(fn, callTest(fn));
})();

(function testNoJsWasmWrapperInliningWithRefArgs() {
  function fn() {
    return 42;
  }

  let builder = new WasmModuleBuilder();
  var kSig_a_a = makeSig([kWasmAnyFunc], [kWasmAnyFunc]);

  builder.addFunction("refTest", kSig_a_a)
    .addBody([
      kExprLocalGet, 0,
    ])
    .exportAs("refTest");

  let instance = builder.instantiate({});
  const refTest = instance.exports.refTest;

  function callTest(f) {
    // Funcref arguments do not get a JS-to-Wasm wrapper, so no inlining.
    return instance.exports.refTest(f);
  }

  %PrepareFunctionForOptimization(callTest);
  assertEquals(refTest, callTest(refTest));
  %OptimizeFunctionOnNextCall(callTest);
  assertEquals(refTest, callTest(refTest));
})();
*/
// Test case for lazy deopts with inlined JS-to-Wasm wrappers.
{
  const iterationCount = 100;
  let arrayIndex = 0;
  function createWasmModuleForLazyDeopt(returnType, createValue, callback) {
    let builder = new WasmModuleBuilder();
    builder.addMemory(1, 1);
    let index = builder.addArray(kWasmI32, true);
    assertEquals(arrayIndex, index);
    let callbackIndex = builder.addImport('env', 'callback', kSig_v_i);

    builder.addFunction("triggerDeopt", makeSig([kWasmI32], [returnType]))
      .addLocals(kWasmI32, 1)
      .addBody([
        ...wasmI32Const(1032),
        ...wasmI32Const(1032),
        kExprI32LoadMem, 0, 0,
        kExprI32Const, 1,
        kExprI32Add,
        kExprLocalTee, 1,
        kExprI32StoreMem, 0, 0,
        kExprBlock, kWasmVoid,
        kExprLocalGet, 1,
        ...wasmI32Const(iterationCount),
        kExprI32Ne,
        kExprBrIf, 0,
        kExprLocalGet, 0,
        kExprCallFunction, callbackIndex,
        kExprEnd,
        ...createValue,
      ]).exportFunc();

    return builder.instantiate({ env: { callback } });
  }

  var globalForI64 = 0;

  (function testJsWasmWrapperInliningWithLazyDeopt() {
    let { triggerDeopt } = createWasmModuleForLazyDeopt(kWasmI64,
      [...wasmI64Const(0x1234567887654321n)], () => globalForI64 = 1).exports;

    function test(arg0) {
      var result = 0;
      for (let i = 0; i < iterationCount + 5; i++) {
        if (i == 2) %OptimizeOsr();
        result = triggerDeopt(arg0 + globalForI64);
      }
      return result;
    }

  %PrepareFunctionForOptimization(test);
  assertEquals(0x1234567887654321n, test(0));
  })();
}
