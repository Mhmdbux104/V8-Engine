// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

(function() {
"use asm";
  var builder = new WasmModuleBuilder();
  builder.addMemory(1, 5, false);
  builder.addFunction("regression_704370", kSig_i_v)
    .addBody([
        kExprI32Const, 0x01,
        kExprNop,
        kExprGrowMemory, 0x00,
        ]).exportFunc();
  module = builder.instantiate();
  assertEquals(0, module.exports.regression_704370());
})();
