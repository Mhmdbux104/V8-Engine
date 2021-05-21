// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --experimental-wasm-gc --wasm-gc-js-interop
// Flags: --expose-gc
// Flags: --no-lazy-feedback-allocation

load("test/mjsunit/wasm/wasm-module-builder.js");

// TODO(ishell): remove once leaked maps could keep NativeModule alive.
let instances = [];

function createStruct_i() {
  let builder = new WasmModuleBuilder();
  builder.addMemory(16);

  const type_index = builder.addStruct([
      {type: kWasmI32, mutability: true},
  ]);

  let sig_a_i = makeSig_r_x(kWasmDataRef, kWasmI32);
  let sig_i_a = makeSig_r_x(kWasmI32, kWasmDataRef);
  builder.addFunction("new_struct", sig_a_i)
    .addBody([
      kExprLocalGet, 0,                              // --
      kGCPrefix, kExprRttCanon, type_index,          // --
      kGCPrefix, kExprStructNewWithRtt, type_index]) // --
    .exportAs("new_struct");

  builder.addFunction("get_field", sig_i_a)
    .addBody([
      kExprLocalGet, 0,                          // --
      kGCPrefix, kExprRttCanon, type_index,      // --
      kGCPrefix, kExprRefCast,                   // --
      kGCPrefix, kExprStructGet, type_index, 0]) // --
    .exportAs("get_field");

  let instance = builder.instantiate();
  instances.push(instance);
  let new_struct = instance.exports.new_struct;
  let get_field = instance.exports.get_field;

  let value = 42;
  let o = new_struct(value);
  let res = get_field(o);
  assertEquals(value, res);
  %DebugPrint(res);

  return o;
}

function createArray_i() {
  let builder = new WasmModuleBuilder();
  builder.addMemory(16);

  const type_index = builder.addArray(kWasmI32);

  let sig_a_i = makeSig_r_x(kWasmDataRef, kWasmI32);
  let sig_i_ai = makeSig([kWasmDataRef, kWasmI32], [kWasmI32]);
  builder.addFunction("new_array", sig_a_i)
    .addBody([
      kExprLocalGet, 0,                             // --
      kExprI32Const, 10,                            // --
      kGCPrefix, kExprRttCanon, type_index,         // --
      kGCPrefix, kExprArrayNewWithRtt, type_index]) // --
    .exportAs("new_array");

  builder.addFunction("array_get", sig_i_ai)
    .addBody([
      kExprLocalGet, 0,                      // --
      kGCPrefix, kExprRttCanon, type_index,  // --
      kGCPrefix, kExprRefCast,               // --
      kExprLocalGet, 1,                      // --
      kGCPrefix, kExprArrayGet, type_index]) // --
    .exportAs("array_get");

  let instance = builder.instantiate();
  instances.push(instance);
  let new_array = instance.exports.new_array;
  let array_get = instance.exports.array_get;
  let array_set = instance.exports.array_get;

  let value = 42;
  let o = new_array(value);
  %DebugPrint(o);
  assertEquals(10, o.length);
  let res = array_get(o);
  %DebugPrint(res);
  assertEquals(value, res);

  return o;
}


(function TestSimpleStructInterop() {
  function f(o) {
    for (let i = 0; i < 4; i++) {
      let v = o.$field0;
      %DebugPrint(v);
    }
  }

  let o = createStruct_i();
  %DebugPrint(o);
//  %DebugPrint(Object.getOwnPropertyDescriptors(o));

  f(o);
  gc();
})();

(function TestSimpleArrayInterop() {
  function f(o) {
    for (let i = 0; i < 4; i++) {
      let len = o.length;
      print("len = " + len);
      %DebugPrint(len);
      // Keyed loads are not supported yet
      // let v0 = o[0];
      // %DebugPrint(v0);
      // let v1 = o[1];
      // %DebugPrint(v1);
    }
  }

  let o = createArray_i();
  %DebugPrint(o);
//  %DebugPrint(Object.getOwnPropertyDescriptors(o));

  f(o);
  gc();
})();
