// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls --expose-fast-api --allow-natives-syntax --turboshaft
// --always-turbofan is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-turbofan
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0
// Flags: --turboshaft-wasm --no-wasm-trap-handler --no-liftoff --wasm-fast-api
// Flags: --expose-gc

load('test/mjsunit/wasm/wasm-module-builder.js');

const fast_c_api = new d8.test.FastCAPI();

(function TestCallCatches() {

  let numThrow = 0;
  let numNoThrow = 0;

  function callThrowingFunction() {
    // foo();
      fast_c_api.throw_no_fallback();
  }

  %PrepareFunctionForOptimization(callThrowingFunction);
  try {
    callThrowingFunction();
    numNoThrow++;
  } catch (e) {
    console.log("caught slow exception");
    numThrow++;
  }
  %OptimizeFunctionOnNextCall(callThrowingFunction);
  try {
    callThrowingFunction();
    numNoThrow++;
  } catch (e) {
    console.log("caught fast exception");
    console.log(e.stack);
    numThrow++;
  }
  try {
    callThrowingFunction();
    numNoThrow++;
  } catch (e) {
    console.log("caught another fast exception");
    numThrow++;
  }

  console.log("Throws: " + numThrow);
  console.log("No throws: " + numNoThrow);
})();

(function TestFunctionCatches() {
  let numThrow = 0;
  let numNoThrow = 0;

  function checkThrow() {
    try {
      fast_c_api.throw_no_fallback();
      numNoThrow++;
    } catch (e) {
      console.log(e.stack);
      numThrow++;
    }
  }

  %PrepareFunctionForOptimization(checkThrow);
  checkThrow();
  %OptimizeFunctionOnNextCall(checkThrow);
  checkThrow();
  checkThrow();

  console.log('Throws: ' + numThrow);
  console.log('No throws: ' + numNoThrow);
})();

(function TestCatchInWebAssembly() {
  console.log("\n Call from WebAssembly\n");
  const fast_c_api = new d8.test.FastCAPI();

  let builder = new WasmModuleBuilder();
  let js_tag = builder.addImportedTag("", "tag", kSig_v_r);

  let kJSThrowRef = builder.addImport("", "throw_ref", kSig_i_r);
  let kPrintRef = builder.addImport("", "print_ref", kSig_v_r);
  try_sig_index = builder.addType(kSig_i_v);
  builder.addFunction("test", kSig_i_r)
    .addBody([
      kExprTry, try_sig_index,
      kExprLocalGet, 0,
      kExprCallFunction, kJSThrowRef,
      kExprCatch, js_tag,
      kExprCallFunction, kPrintRef,
      kExprI32Const, 1,
      kExprEnd,
    ])
    .exportFunc();

  let instance = builder.instantiate({
    "": {
      throw_ref: Function.prototype.call.bind(fast_c_api.throw_no_fallback),
      print_ref: e => console.log(e.stack),
      tag: WebAssembly.JSTag,
    }
  });
  // Catch with implicit wrapping.
  assertSame(1, instance.exports.test(fast_c_api));
  console.log("Wasm finished successfully");
})();

(function TestCatchInWebAssemblyFromReentrance() {
  console.log("\n Call from WebAssembly\n");
  const fast_c_api = new d8.test.FastCAPI();

  let builder = new WasmModuleBuilder();
  let js_tag = builder.addImportedTag("", "tag", kSig_v_r);

  let kJSThrowRef = builder.addImport("", "throw_ref", kSig_i_r);
  let kPrintRef = builder.addImport("", "print_ref", kSig_v_r);
  try_sig_index = builder.addType(kSig_i_v);
  builder.addFunction("test", kSig_i_r)
    .addBody([
      kExprTry, try_sig_index,
      kExprLocalGet, 0,
      kExprCallFunction, kJSThrowRef,
      kExprCatch, js_tag,
      kExprCallFunction, kPrintRef,
      kExprI32Const, 1,
      kExprEnd,
    ])
    .exportFunc();

  let instance = builder.instantiate({
    "": {
      throw_ref: Function.prototype.call.bind(fast_c_api.call_to_js),
      // throw_ref: Function.prototype.call.bind(fast_c_api.throw_no_fallback),
      print_ref: e => console.log(e),
      tag: WebAssembly.JSTag,
    }
  });
  // Catch with implicit wrapping.
  assertSame(1, instance.exports.test(fast_c_api));
  console.log("Wasm finished successfully");
})();
