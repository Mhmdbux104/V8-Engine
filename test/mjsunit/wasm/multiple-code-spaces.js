// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --no-wasm-tier-up
// Flags: --wasm-far-jump-table --wasm-max-initial-code-space-reservation=1

load('test/mjsunit/wasm/wasm-module-builder.js');

// Instantiate bigger modules, until at least four separate code spaces have
// been allocated.
// Each function calls through many of the previous functions to execute the
// jump table(s) sufficiently.

let num_functions = 1000;
while (true) {
  print(`Trying ${num_functions} functions...`);
  if (num_functions > 1e6) {
    throw new Error('We should have hit four code spaces by now');
  }
  const builder = new WasmModuleBuilder();
  builder.addFunction('zero', kSig_i_i).addBody([kExprGetLocal, 0]);
  for (let i = 1; i < num_functions; ++i) {
    builder.addFunction('f' + i, kSig_i_i).addBody([
      kExprGetLocal, 0,
      kExprI32Const, 1,
      kExprI32Add,
      kExprCallFunction, ...wasmSignedLeb(Math.floor(i / 10))
    ]);
  }
  builder.addExport('f', num_functions - 1);
  const instance = builder.instantiate();
  let expected = 17;
  for (let i = num_functions - 1; i > 0; i = Math.floor(i / 10)) ++expected;
  assertEquals(expected, instance.exports.f(17));
  const num_code_spaces = %WasmNumCodeSpaces(instance);
  print(`--> ${num_code_spaces} code spaces.`);
  if (num_code_spaces >= 4) break;
  num_functions *= 2;
}
