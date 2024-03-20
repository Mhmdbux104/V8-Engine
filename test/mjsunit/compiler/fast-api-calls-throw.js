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

load('test/mjsunit/wasm/wasm-module-builder.js');

(function TestCallCatches() {
  const fast_c_api = new d8.test.FastCAPI();

  let numThrow = 0;
  let numNoThrow = 0;

  function checkThrow() {
      fast_c_api.throw_no_fallback();
  }

  %PrepareFunctionForOptimization(checkThrow);
  try {
    checkThrow();
    numNoThrow++;
  } catch (e) {
    console.log("caught slow exception");
    numThrow++;
  }
  %OptimizeFunctionOnNextCall(checkThrow);
  try {
    checkThrow();
    numNoThrow++;
  } catch (e) {
    console.log("caught fast exception");
    numThrow++;
  }
  try {
    checkThrow();
    numNoThrow++;
  } catch (e) {
    console.log("caught another fast exception");
    numThrow++;
  }

  console.log("Throws: " + numThrow);
  console.log("No throws: " + numNoThrow);
});//();

// (function TestFunctionCatches() {
//   const fast_c_api = new d8.test.FastCAPI();
//
//   let numThrow = 0;
//   let numNoThrow = 0;
//
//   function DoThrow() {
//     throw ("Hello World");
//   }
//
//   function checkThrow() {
//     try {
//       fast_c_api.throw_no_fallback();
//       numNoThrow++;
//       DoThrow();
//     } catch (e) {
//       numThrow++;
//     }
//   }
//
//   %PrepareFunctionForOptimization(checkThrow);
//   checkThrow();
//   %OptimizeFunctionOnNextCall(checkThrow);
//   checkThrow();
//   checkThrow();
//
//   console.log('Throws: ' + numThrow);
//   console.log('No throws: ' + numNoThrow);
// })();

(function TestCatchJSTag() {
  console.log("\n Call from WebAssembly\n");
  const fast_c_api = new d8.test.FastCAPI();

  let builder = new WasmModuleBuilder();
  let js_tag = builder.addImportedTag("", "tag", kSig_v_r);

  let kJSThrowRef = builder.addImport("", "throw_ref", kSig_i_r);
  try_sig_index = builder.addType(kSig_i_v);
  builder.addFunction("test", kSig_i_r)
    .addBody([
      kExprTry, try_sig_index,
      kExprLocalGet, 0,
      kExprCallFunction, kJSThrowRef,
      kExprCatch, js_tag,
      kExprDrop,
      kExprI32Const, 1,
      kExprEnd,
    ])
    .exportFunc();

  let instance = builder.instantiate({
    "": {
      throw_ref: Function.prototype.call.bind(fast_c_api.throw_no_fallback),
      tag: WebAssembly.JSTag,
    }
  });
  // Catch with implicit wrapping.
  assertSame(1, instance.exports.test(fast_c_api));
})();
