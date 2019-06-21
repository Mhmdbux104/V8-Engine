// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm

load("test/mjsunit/wasm/wasm-module-builder.js");

// Tests that calls to a function and calls to a stub won't share a relocation.

var main = (function () {
  var builder = new WasmModuleBuilder();

  builder.addFunction("foo", kSig_v_v)
    .addBody([]);

  builder.addFunction("main", kSig_v_v)
    .addBody([kExprCallFunction, 0, kExprUnreachable])
    .exportAs("main");

  return builder.instantiate().exports.main;
})();

// Check that 'TrapUnreachable' is the 0th stub.
assertEquals(0, kTrapUnreachable);
assertTraps(kTrapUnreachable, main);
