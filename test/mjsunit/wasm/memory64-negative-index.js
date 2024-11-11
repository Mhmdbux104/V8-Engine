// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turboshaft-wasm --allow-natives-syntax --experimental-wasm-memory64

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
let $mem0 = builder.addMemory64(1, undefined);
let $mem1 = builder.addMemory64(92438, undefined);

builder.addFunction("main", kSig_i_i).exportFunc().addBody([
  ...wasmI64Const(-1n),
  kExprI32LoadMem16S, 65, 1, 0,
]);

const instance = builder.instantiate({});
assertTraps(kTrapMemOutOfBounds, () => instance.exports.main(0));
%WasmTierUpFunction(instance.exports.main);
assertTraps(kTrapMemOutOfBounds, () => instance.exports.main(0));
