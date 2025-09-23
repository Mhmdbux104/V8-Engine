// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --trace-wasm-tables --no-liftoff

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

var builder = new WasmModuleBuilder();

let funcref_table = builder.addTable(kWasmFuncRef, 2).index;
let externref_table = builder.addTable(kWasmExternRef, 2).index;

let func_a = builder.addFunction("a", kSig_v_v).addBody([]);
let func_b = builder.addFunction("b", kSig_v_v).addBody([]);
builder.addActiveElementSegment(funcref_table, wasmI32Const(0), [
  [kExprRefFunc, func_a.index],
  [kExprRefFunc, func_b.index]
], kWasmFuncRef);

builder.addFunction('set_funcref', kSig_v_i)
    .addBody([
        kExprLocalGet, 0,
        kExprRefFunc, func_a.index,
        kExprTableSet, funcref_table
    ]).exportFunc();
builder.addFunction('get_funcref', kSig_v_i)
    .addBody([kExprLocalGet, 0, kExprTableGet, funcref_table, kExprDrop])
    .exportFunc();

builder.addFunction('set_externref', makeSig([kWasmI32, kWasmExternRef], []))
    .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprTableSet, externref_table])
    .exportFunc();
builder.addFunction('get_externref', kSig_v_i)
    .addBody([kExprLocalGet, 0, kExprTableGet, externref_table, kExprDrop])
    .exportFunc();

let module = builder.instantiate();

module.exports.set_funcref(0);
module.exports.get_funcref(0);

module.exports.set_externref(1, {x: 1});
module.exports.get_externref(1);
