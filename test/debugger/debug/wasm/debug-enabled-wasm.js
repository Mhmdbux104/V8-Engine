// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --liftoff --wasm-tier-up --no-stress-opt

load("test/mjsunit/wasm/wasm-module-builder.js");

const Debug = new DebugWrapper();
Debug.enable();

const num_functions = 2;

// Create a simple Wasm script.
function create_builder() {
  const builder = new WasmModuleBuilder();
  for (let i = 0; i < num_functions; ++i) {
    builder.addFunction('f' + i, kSig_i_v)
        .addBody(wasmI32Const(i))
        .exportFunc();
  }
  return builder;
}

const instance = create_builder().instantiate();

// Disable and re-enable the Debugger.
Debug.disable();
Debug.enable();

function check(instance) {
  for (let i = 0; i < num_functions; ++i) {
    assertTrue(%IsLiftoffFunction(instance.exports['f' + i]));
  }
}

check(instance);

async function testTierDownToLiftoffAsync() {
  const asyncInstance = await create_builder().asyncInstantiate();
  check(asyncInstance);
}

assertPromiseResult(testTierDownToLiftoffAsync());
