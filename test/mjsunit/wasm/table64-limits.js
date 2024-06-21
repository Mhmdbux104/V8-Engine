// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-memory64

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

// The table size is up to 10M.
const oob_size = 10000001;

function err_msg(limit, loc) {
  return `WebAssembly.Module(): ${limit} table elements size \
(${oob_size} elements) is larger than implementation limit \
(10000000 elements) @+${loc}`;
}

(function TestTable64OOBInitialSize() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addTable64(kWasmAnyFunc, oob_size).exportAs('table').index;

  assertThrows(
      () => builder.instantiate().exports, WebAssembly.CompileError,
      err_msg('initial', '13'));
})();

(function TestTable64OOBMaxSize() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addTable64(kWasmAnyFunc, 1, oob_size).exportAs('table').index;

  assertThrows(
      () => builder.instantiate().exports, WebAssembly.CompileError,
      err_msg('maximum', '14'));
})();

(function TestImportOOBInitialSize() {
  print(arguments.callee.name);
  // This throws: RangeError: WebAssembly.Table(): Property 'initial': value
  // 10000001 is above the upper bound 10000000
  let import_table = new WebAssembly.Table(
      {element: 'anyfunc', initial: oob_size, maximum: 1, index: 'i64'});

  // let builder = new WasmModuleBuilder();
  // builder.addImportedTable(
  //     'imports', 'table', oob_size, 1, kWasmAnyFunc, /* table64 */ true);
  // builder.instantiate({imports: {table: import_table}});
})();
