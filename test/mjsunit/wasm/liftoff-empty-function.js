// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --liftoff --wasm-async-compilation
// Flags: --no-future --no-wasm-tier-up

load('test/mjsunit/wasm/wasm-constants.js');
load('test/mjsunit/wasm/wasm-module-builder.js');

(function testLiftoffFlag() {
  const builder = new WasmModuleBuilder();
  builder.addFunction('empty', kSig_v_v)
      .addBody([])
      .exportFunc();

  const module = new WebAssembly.Module(builder.toBuffer());
  const instance = new WebAssembly.Instance(module);

  assertTrue(%IsLiftoffFunction(instance.exports.empty));
  instance.exports.empty();
})();
