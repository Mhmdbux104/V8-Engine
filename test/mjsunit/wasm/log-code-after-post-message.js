// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Worker /////////////////////////////////////////////////
const workerScript = WorkerOnProfileEnd.toString() +
    '\npostMessage("Starting worker");' +
    '\nd8.profiler.setOneShotOnProfileEndListener(WorkerOnProfileEnd);' +
    // Code logging happens for all code objects when profiling gets started,
    // and when new code objects appear after profiling has started. We want to
    // test the second scenario here. As new code objects appear as the
    // parameter of {OnMessage}, we have to start profiling already here before
    // {onMessage} is called.
    '\nconsole.profile();' +
    '\nonmessage = ' + WorkerOnMessage.toString();

    function WorkerOnMessage(wasm_module) {
      WebAssembly.instantiate(wasm_module).then(instance => {
        instance.exports.fib(30);
        console.profileEnd();
      });
    }

    function WorkerOnProfileEnd(profile) {
      postMessage(profile.indexOf('fib'));
    }

    // Main thread ///////////////////////////////////////////
    const worker = new Worker(workerScript, {type: 'string'});

assertEquals("Starting worker", worker.getMessage());

const builder = new WasmModuleBuilder();
builder.addFunction('fib', kSig_i_i)
    .addBody([
      kExprLocalGet, 0,
      kExprLocalGet, 0,
      kExprI32Const, 2,
      kExprI32LeS,  // i < 2 ?
      kExprBrIf, 0, // --> return i
      kExprI32Const, 1, kExprI32Sub,  // i - 1
      kExprCallFunction, 0, // fib(i - 1)
      kExprLocalGet, 0, kExprI32Const, 2, kExprI32Sub,  // i - 2
      kExprCallFunction, 0, // fib(i - 2)
      kExprI32Add
    ])
    .exportFunc();
const wasm_module = builder.toModule();
worker.postMessage(wasm_module);
assertTrue(worker.getMessage() > 0);
