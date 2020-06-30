// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load('test/mjsunit/wasm/wasm-module-builder.js');

function workerFunction(module) {
  let instance = new WebAssembly.Instance(module);
  instance.exports.main();
  postMessage('finished');
}

let worker = new Worker(`onmessage = ${workerFunction}`, {type: 'string'});

var builder = new WasmModuleBuilder();
builder.addMemory(1, 1, true);
builder.addFunction('main', kSig_v_v)
    .addLocals({i32_count: 4})
    .addBody([
      kExprLoop, kWasmStmt,    // -
      kExprI32Const, 0,        // memory address
      kExprLocalGet, 0,        // increase variable by 1
      kExprI32Const, 1,        // -
      kExprI32Add,             // -
      kExprLocalTee, 0,        // -
      kExprI32StoreMem, 0, 0,  // store new value to address 0
      kExprBr, 0,              // repeat
      kExprEnd,                // -
    ])
    .exportFunc()

var module = builder.toModule();

worker.postMessage(module);
worker.getMessage();
worker.terminate();
