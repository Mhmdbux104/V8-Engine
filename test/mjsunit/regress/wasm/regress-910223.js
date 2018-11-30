// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --liftoff --wasm-trap-handler

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

function testFloatMax() {
  const builder = new WasmModuleBuilder();
  builder.addFunction("max", kSig_d_d)
      .addBody([kExprGetLocal, 0,
                kExprGetLocal, 0,
                kExprF64Max])
      .exportFunc();
  const instance = builder.instantiate();
  assertEquals(instance.exports.max(90.4), 90.4);
}
testFloatMax();
