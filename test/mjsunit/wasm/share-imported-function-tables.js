// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

function getDummy(val) {
  let builder = new WasmModuleBuilder();
  builder.addFunction('dummy', kSig_i_v)
      .addBody([kExprI32Const, val])
      .exportAs('dummy');
  return builder.instantiate().exports.dummy;
}

let kTableSize = 10000000;
let kInstanceNum = 50000;

(function TestSharingImportedFunctionTable() {
  print(arguments.callee.name);

  let dummy = getDummy(3);
  let table =
      new WebAssembly.Table({element: 'anyfunc', initial: kTableSize, maximum: kTableSize}, dummy);
  assertEquals(table.get(1111)(), 3);

  let builder = new WasmModuleBuilder();
  builder.addImportedTable('m', 'table', kTableSize, kTableSize);
  let module = builder.toModule();
  let array = [];
  for (var i = 0; i < kInstanceNum; i++) {
    console.log(i);
    let instance = new WebAssembly.Instance(module, {m: {table: table}});
    array.push(instance);
  }
})();
