// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbolev --no-maglev --turbolev-inline-js-wasm-wrappers
// Flags: --allow-natives-syntax --trace-deopt

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');
d8.file.execute('test/mjsunit/mjsunit.js');
d8.file.execute('test/message/js-wasm-wrapper-inlining-lazy-deopt.inlined');

{ // Test i64.
  var globalForI64 = 0;
  let { triggerDeopt } = createWasmModuleForLazyDeopt(kWasmI64,
    [...wasmI64Const(0x1234567887654321n)], () => globalForI64 = 1).exports;

  function test(arg0) {
    var result = 0;
    for (let i = 0; i < iterationCount + 5; i++) {
      if (i == 2) % OptimizeOsr();
      result = triggerDeopt(arg0 + globalForI64);
    }
    return result;
  }

  %PrepareFunctionForOptimization(test);
  assertEquals(0x1234567887654321n, test(0));
  %OptimizeFunctionOnNextCall(test);
  assertEquals(0x1234567887654321n, test(0));
}
