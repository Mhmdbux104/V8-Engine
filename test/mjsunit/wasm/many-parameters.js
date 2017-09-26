// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load('test/mjsunit/wasm/wasm-constants.js');
load('test/mjsunit/wasm/wasm-module-builder.js');

let types = [kWasmI32, kWasmF32, kWasmF64];

function f(values, shift, ...args) {
  assertEquals(values.length, args.length, 'number of arguments');
  args.forEach((arg_val, idx) => {
    assertEquals(
        values[(idx + shift) % args.length], arg_val,
        'arg #' + idx + ', shifted by ' + shift);
  });
}

for (let type of types) {
  for (let num_params = 3; num_params < 32; num_params += 4) {
    print('Testing ' + num_params + ' parameters of type ' + type + '...');
    for (let shift = 2; shift <= 5; shift += 3) {
      let builder = new WasmModuleBuilder();

      let params = new Array(num_params).fill(type);
      let body = [];
      for (let idx = 0; idx < num_params; idx += 1) {
        body.push(kExprGetLocal, (idx + shift) % num_params);
      }
      body.push(kExprCallFunction, 0);
      sig = makeSig(params, []);
      builder.addImport('', 'f', sig);
      builder.addFunction(undefined, sig).addBody(body).exportAs('main');
      let values = new Array(num_params)
                       .fill(0)
                       .map(() => Math.floor(Math.random() * 65536));

      instance = builder.instantiate({'': {'f': f.bind(null, values, shift)}});
      instance.exports.main(...values);
    }
  }
}
