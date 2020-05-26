// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --trace-wasm --no-wasm-tier-up --liftoff --no-stress-opt

load('test/mjsunit/wasm/wasm-module-builder.js');

let builder = new WasmModuleBuilder();
let kGrowFunction = builder.addFunction('grow', kSig_v_v)
                        .addBody([kExprNop])
                        .exportFunc()
                        .index;
builder.addFunction('main', kSig_v_v)
    .addBody([kExprCallFunction, kGrowFunction])
    .exportAs('main');

let instance = builder.instantiate();
instance.exports.main();
