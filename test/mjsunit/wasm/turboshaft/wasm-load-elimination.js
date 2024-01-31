// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turboshaft-wasm

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

let random = 0;

function f() {
  random = 78;
}

(function TestGlobalGet() {
  var builder = new WasmModuleBuilder();

  let g1 = builder.addGlobal(kWasmI32, false, wasmI32Const(12));
  var sig_index = builder.addType(kSig_i_v);
  builder.addImport("q", "func", kSig_v_v);
  builder.addFunction("main", sig_index)
    .addBody([
      kExprGlobalGet, g1.index,
      kExprCallFunction, 0,
      kExprGlobalGet, g1.index,
      kExprI32Add])
    .exportAs("main");

  var main = builder.instantiate({q: {func: f}}).exports.main;

  assertEquals(24, main());
  assertEquals(random, 78);
})();



// (function TestGlobalGet() {
//   print(arguments.callee.name);

//   let builder = new WasmModuleBuilder();

//   let g1 = builder.addGlobal(kWasmI32, false, wasmI32Const(12));
//   let g2 = builder.addGlobal(kWasmI32, true, wasmI32Const(10));
//   let sig_index = builder.addType(kSig_i_i);
//   builder.addMemory(1, 1, false);
//   builder.addFunction("repeated_get", sig_index)
//     .addBody([
//       kExprGlobalGet, g1.index,
//       kExprLocalGet, 0,
//       kExprLocalGet, 0,
//       kExprI32StoreMem, 0, 0,
//       kExprGlobalGet, g1.index,
//       kExprI32Add,
//     ])
//     .exportAs("repeated_get");


//   let module = new WebAssembly.Module(builder.toBuffer());
//   let instance = new WebAssembly.Instance(module);

//   let a = instance.exports.repeated_get(0);
//   assertEquals(a, 36);
// })();
