// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-simd

load("test/mjsunit/wasm/wasm-module-builder.js");

(function TestS128() {
  var builder = new WasmModuleBuilder();
  var g = builder.addGlobal(kWasmS128);
  g.init = [1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0];

  builder.addFunction("get", kSig_i_v)
    .addBody([
      kExprGlobalGet, g.index,
      kSimdPrefix, kExprI32x4ExtractLane, 0])
    .exportAs("get");

  var instance = builder.instantiate();
  assertEquals(1, instance.exports.get());
})();
