// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --liftoff --wasm-tier-up --no-stress-opt

load("test/mjsunit/wasm/wasm-module-builder.js");

const Debug = new DebugWrapper();
Debug.enable();

const num_functions = 2;

// Create a simple Wasm script.
function create_builder(delta = 0) {
  const builder = new WasmModuleBuilder();
  for (let i = 0; i < num_functions; ++i) {
    builder.addFunction('f' + i, kSig_i_v)
        .addBody(wasmI32Const(i + delta))
        .exportFunc();
  }
  return builder;
}

const instance = create_builder().instantiate();

function check(instance) {
  for (let i = 0; i < num_functions; ++i) {
    assertTrue(%IsLiftoffFunction(instance.exports['f' + i]));
  }
}

// Test with disable and re-enable the Debugger.
check(instance);
Debug.disable();
const instance1 = create_builder(2*num_functions).instantiate();
Debug.enable();
check(instance1);

// Async.
async function testTierDownToLiftoffAsync() {
  Debug.disable();
  Debug.enable();
  const asyncInstance = await create_builder(num_functions).asyncInstantiate();
  check(asyncInstance);
  Debug.disable();
  const asyncInstance1 = await create_builder(3*num_functions).asyncInstantiate();
  Debug.enable();
  check(asyncInstance1);
}

assertPromiseResult(testTierDownToLiftoffAsync());
