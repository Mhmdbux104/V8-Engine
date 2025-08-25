// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbolev --turbolev-inline-js-wasm-wrappers --no-maglev
// Flags: --trace-turbo-inlining --trace-deopt
// Flags: --allow-natives-syntax

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');
d8.file.execute('test/mjsunit/mjsunit.js');

(function testJsWasmWrapperInliningWithI32Args() {
  var builder = new WasmModuleBuilder();

  builder.addFunction("squareI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Mul])
    .exportAs("squareI32");

  let instance = builder.instantiate({});

  let square = instance.exports.squareI32;
  function callSquare(n) {
    return square(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  assertEquals(1, callSquare(1));
  %OptimizeFunctionOnNextCall(callSquare);
  assertEquals(9, callSquare(3));

  // Convertible arguments do not trigger a deopt, but are converted to 0.
  assertEquals(0, callSquare({ x: 4 }));
  assertEquals(0, callSquare("test"));
  assertEquals(0, callSquare(undefined));

  // Non convertible arguments throws an exception.
  assertThrows(
    () => callSquare(2n), TypeError);

  // Eager-deopt expected if we change the callee.
  square = (a) => a + a;
  assertEquals(6, callSquare(3));
})();

(function testJsWasmWrapperInliningWithDifferentModules() {
  var builder1 = new WasmModuleBuilder();
  builder1.addFunction("squareI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Mul])
    .exportAs("squareI32");
  let instance1 = builder1.instantiate({});

  let square = instance1.exports.squareI32;
  function callSquare(n) {
    return square(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  assertEquals(25, callSquare(5));
  %OptimizeFunctionOnNextCall(callSquare);
  assertEquals(9, callSquare(3));

  var builder2 = new WasmModuleBuilder();
  builder2.addFunction("doubleI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Add])
    .exportAs("squareI32");  // Export with same function name.
  let instance2 = builder2.instantiate({});

  // Eager-deopt expected if we change the callee.
  square = instance2.exports.squareI32;
  assertEquals(6, callSquare(3));
})();

(function testJsWasmWrapperInliningOfSameExportedImportedFunction() {
  var builder1 = new WasmModuleBuilder();
  builder1.addFunction("squareI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Mul])
    .exportAs("squareI32");
  builder1.addFunction("doubleI32", kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Add])
    .exportAs("doubleI32");
  let instance1 = builder1.instantiate({});

  let square = instance1.exports.squareI32;
  function callSquare(n) {
    return square(n);
  }

  %PrepareFunctionForOptimization(callSquare);
  assertEquals(25, callSquare(5));
  %OptimizeFunctionOnNextCall(callSquare);
  assertEquals(9, callSquare(3));

  var builder2 = new WasmModuleBuilder();
  builder2.addImport("o", "fn", kSig_i_i);
  builder2.addExport("fn", 0);
  let instance2 = builder2.instantiate({
    o: { fn: instance1.exports.squareI32 }
  });
  // No deopt expected because it is the same function.
  square = instance2.exports.fn;
  assertEquals(9, callSquare(3));

  var builder3 = new WasmModuleBuilder();
  builder3.addImport("o", "fn", kSig_i_i);
  builder3.addExport("fn", 0);
  let instance3 = builder2.instantiate({
    o: { fn: instance1.exports.doubleI32 }
  });
  // Deopt expected because it is a different function.
  square = instance3.exports.fn;
  assertEquals(6, callSquare(3));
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

  // Invalid arguments throw an exception.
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

  // Non convertible arguments throw an exception.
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

  // Non convertible arguments throw an exception.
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
