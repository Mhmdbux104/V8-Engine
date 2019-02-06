// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-stress-opt --wasm-num-compilation-tasks=0

load('test/mjsunit/wasm/wasm-module-builder.js');

// Test that compilation completes even without any background compile tasks.

var builder = new WasmModuleBuilder();
for (var i = 0; i < 10; ++i) {
  builder.addFunction('fun' + i, kSig_i_v)
      .addBody([...wasmI32Const(i)])
      .exportFunc();
}
print('Instantiating synchronously.');
builder.instantiate();
print('Done.');
print('Instantiating asynchronously.');
builder.asyncInstantiate()
    .then(_ => print('Done.'));
