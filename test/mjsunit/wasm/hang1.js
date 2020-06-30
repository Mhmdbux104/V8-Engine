// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load('test/mjsunit/wasm/wasm-module-builder.js');

var builder = new WasmModuleBuilder();

builder.addFunction('main', kSig_v_v)
    .addLocals({i32_count: 4})
    .addBody([
      kExprLoop, kWasmStmt,    // -
      kExprBr, 0,              // -
      kExprEnd,                // -
    ])
    .exportFunc()

var instance = builder.instantiate();
instance.exports.main();
