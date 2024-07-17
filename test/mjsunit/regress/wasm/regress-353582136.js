// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turboshaft-wasm --wasm-deopt --allow-natives-syntax --wasm-staging
// Flags: --wasm-inlining-ignore-call-counts --liftoff

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
let $sig6 = builder.addType(makeSig([], []));
let $sig7 = builder.addType(kSig_v_v);
let $sig8 = builder.addType(kSig_v_v);
let $sig9 = builder.addType(makeSig([
  kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32], []));
let $sig10 = builder.addType(kSig_i_i);

let callee_017 = builder.addFunction("callee_0", $sig6);
let callee_118 = builder.addFunction("callee_1", $sig6);
let inlinee_022 = builder.addFunction("inlinee_0", $sig7).exportFunc();
let inlinee_123 = builder.addFunction("inlinee_1", $sig8).exportFunc();
let inlinee_224 = builder.addFunction("inlinee_2", $sig9).exportFunc();
let main25 = builder.addFunction("main", $sig10).exportFunc();
let $global0 = builder.addGlobal(kWasmI32, true, false, wasmI32Const(0));
let $table0 = builder.addTable(kWasmFuncRef, 8, 8);
let $segment0 = builder.addActiveElementSegment($table0.index, wasmI32Const(0),
  [[kExprRefFunc, callee_017.index], [kExprRefFunc, callee_118.index]],
  kWasmFuncRef);

callee_017.addBody([]);
callee_118.addBody([]);

// func $inlinee_0: [] -> []
inlinee_022.addBody([
    kExprGlobalGet, $global0.index,
    kExprTableGet, $table0.index,
    kGCPrefix, kExprRefCast, $sig6,
    kExprCallRef, $sig6,
  ]);

// func $inlinee_1: [] -> []
inlinee_123.addBody([
    kExprCallFunction, inlinee_022.index,
  ]);

// func $inlinee_2: [$var0:kWasmI32, $var1:kWasmI32, $var2:kWasmI32, $var3:kWasmI32, $var4:kWasmI32, $var5:kWasmI32, $var6:kWasmI32] -> []
inlinee_224.addBody([
    kExprReturnCall, inlinee_123.index,
  ]);

// func $main: [kWasmI32] -> [kWasmI32]
main25.addBody([
    kExprLocalGet, 0,  // $var0
    kExprGlobalSet, $global0.index,
    kExprI32Const, 1,
    ...wasmI32Const(-1),
    ...wasmI32Const(1),
    ...wasmI32Const(1),
    ...wasmI32Const(1),
    ...wasmI32Const(1),
    ...wasmI32Const(1),
    kExprCallFunction, inlinee_224.index,
    ...wasmI32Const(214),
  ]);

const instance = builder.instantiate({});
let wasm = instance.exports;

assertEquals(214, wasm.main(0));
%WasmTierUpFunction(wasm.inlinee_2);
assertEquals(214, wasm.main(0));
assertEquals(214, wasm.main(1));
