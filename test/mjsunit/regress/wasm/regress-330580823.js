// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-stringref

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
let mem = builder.addMemory(16, 32);
builder.addFunction(undefined, kSig_i_iii)
    .addBody([
      ...wasmI32Const(-61),
      kExprI32Const, 1,
      ...GCInstr(kExprStringNewUtf8Try), mem,
      kExprI32Const, 11,
      kExprBr, 0,
    ]).exportAs('main');

let kBuiltins = {builtins: ['js-string', 'text-decoder', 'text-encoder']};
const instance = builder.instantiate({}, kBuiltins);

assertTraps(kTrapMemOutOfBounds, () => instance.exports.main(1, 2, 3));
