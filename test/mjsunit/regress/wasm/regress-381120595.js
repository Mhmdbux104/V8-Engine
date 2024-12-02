// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-wasm-inlining --no-enable-avx -no-liftoff --wasm-staging

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

let builder = new WasmModuleBuilder();
let noop = builder.addFunction("noop", kSig_v_v).addBody([]).index;
builder.addFunction("main", kSig_d_v)
.addLocals(kWasmS128, 1)
.addBody([
    kExprLocalGet, 0,
    kExprLocalGet, 0,
    kExprCallFunction, noop,
    ...SimdInstr(kExprF64x2Add),
    kSimdPrefix, kExprF64x2ExtractLane, 0x00,
]).exportFunc();

let instance = builder.instantiate();
instance.exports.main();
