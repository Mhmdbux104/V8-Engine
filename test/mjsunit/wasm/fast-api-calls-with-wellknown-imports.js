// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls --expose-fast-api --no-liftoff

load('test/mjsunit/wasm/wasm-module-builder.js');

const fast_c_api = new d8.test.FastCAPI();

const boundImport = Function.prototype.call.bind(fast_c_api.add_all_no_options);

const builder = new WasmModuleBuilder();
const sig = makeSig(
  [
    kWasmExternRef, kWasmI32, kWasmI32, kWasmI32, kWasmI64, kWasmI64,
    kWasmF32, kWasmF64
  ],
  [kWasmF64],
);
const imp2 = builder.addImport("mod", "faa", sig);
const imp_index = builder.addImport("mod", "foo", sig);
builder.addFunction("main", sig).addBody([
kExprLocalGet, 0,
kExprLocalGet, 1,
kExprLocalGet, 2,
kExprLocalGet, 3,
kExprLocalGet, 4,
kExprLocalGet, 5,
kExprLocalGet, 6,
kExprLocalGet, 7,
kExprCallFunction, imp_index
]).exportFunc();

const instance = builder.instantiate(
    {'mod': {'faa': fast_c_api.add_all, 'foo': boundImport}});
for (let i = 0; i < 10; ++i) {
  assertEquals(
      instance.exports.main(fast_c_api, false, 1, 2, 3n, 4n, 5, 6),
      1 + 2 + 3 + 4 + 5 + 6);
}
assertThrows(_ => instance.exports.main(12, false, 1, 2, 3n, 4n, 5, 6), TypeError);
assertThrows(_ => instance.exports.main({}, false, 1, 2, 3n, 4n, 5, 6), TypeError);
