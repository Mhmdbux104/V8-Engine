// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --experimental-wasm-gc
// Flags: --no-lazy-feedback-allocation

load("test/mjsunit/wasm/wasm-module-builder.js");

function createStruct_i() {
  var builder = new WasmModuleBuilder();
//  builder.addMemory(1, 1, false);
  builder.addMemory(16);

  const type_index = builder.addStruct([
      {type: kWasmI32, mutability: true},
  ]);

  var sig_a_i = makeSig_r_xx(kWasmAnyRef, kWasmI32);
  var sig_i_a = makeSig_r_x(kWasmI32, kWasmAnyRef);
  builder.addFunction("producer", sig_a_i)
    .addBody([
      kExprLocalGet, 0,                              // --
      kGCPrefix, kExprRttCanon, type_index,          // --
      kGCPrefix, kExprStructNewWithRtt, type_index]) // --
    .exportAs("producer");

  builder.addFunction("consumer", sig_i_a)
    .addBody([
      kExprLocalGet, 0,                                 // --
      kGCPrefix, kExprRttCanon, type_index,             // --
      kGCPrefix, kExprRefCast, kWasmAnyRef, type_index, // --
      kGCPrefix, kExprStructGet, type_index, 0])        // --
    .exportAs("consumer");

  var module = builder.instantiate();
  var producer = module.exports.producer;
  var consumer = module.exports.consumer;

  var o = producer(42);
//  %DebugPrint(o);
//  %SystemBreak();

  var res = consumer(o);
//  %DebugPrint(res);

  return o;;
}

function f(o) {
  for (let i = 0; i < 4; i++) {
    let v = o.a;
    %DebugPrint(v);
  }
}

let o = createStruct_i();
%DebugPrint(o);
%SystemBreak();

f(o);

//%DebugPrint(Object.getOwnPropertyDescriptors(o));


/*
function testCallImport(func, expected, a, b) {
  var builder = new WasmModuleBuilder();

  var sig_index = builder.addType(kSig_i_dd);
  builder.addImport("mod", "func", sig_index);
  builder.addFunction("main", sig_index)
    .addBody([
      kExprLocalGet, 0,            // --
      kExprLocalGet, 1,            // --
      kExprCallFunction, 0])         // --
    .exportAs("main");

  var main = builder.instantiate({mod: {func: func}}).exports.main;
  %DebugPrint(main);

  assertEquals(expected, main(a, b));
}

var global = (function() { return this; })();

function sloppyReceiver(a, b) {
  assertEquals(global, this);
  assertEquals(333.3, a);
  assertEquals(44.4, b);
  return 11;
}

function strictReceiver(a, b) {
  'use strict';
  assertEquals(undefined, this);
  assertEquals(555.5, a);
  assertEquals(66.6, b);
  return 22;
}

testCallImport(sloppyReceiver, 11, 33.3, 44.4);
//testCallImport(strictReceiver, 22, 55.5, 66.6);
//*/
