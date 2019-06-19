// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm

load("test/mjsunit/wasm/wasm-module-builder.js");

// Tests that calls to a function and calls to a stub won't share a relocation.
// Note: This test relies on the fact that 'TrapUnreachable' is the 0th stub.

var main = (function () {
  var builder = new WasmModuleBuilder();

  builder.addFunction("foo", kSig_v_v)
    .addBody([]);

  builder.addFunction("main", kSig_v_v)
    .addBody([kExprCallFunction, 0, kExprUnreachable])
    .exportAs("main");

  return builder.instantiate().exports.main;
})();

var exception = "";
try {
    assertEquals(0, main());
} catch(e) {
    print("correctly caught: " + e);
    exception = e;
}
assertEquals("unreachable", exception.message);
