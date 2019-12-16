// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --wasm-tier-up --opt
load("test/mjsunit/wasm/wasm-module-builder.js");

var builder = new WasmModuleBuilder();
var fun = builder.addFunction('wasm_f', kSig_i_ii)
// input is 2 args of type int and output is int
.addBody([
  kExprLocalGet, 0, // local.get i0
  kExprLocalGet, 1, // local.get i1
  kExprI32Sub]) // i32.sub i0 i1
.exportFunc();
const instance = builder.instantiate();
const f = instance.exports.wasm_f;
assertEquals(f(3,2), 1);
assertEquals(fun.index, 0);
assertFalse(%IsLiftoffFunction(f));

%WasmTierDownFunction(instance, fun.index);
assertFalse(%IsLiftoffFunction(f));

%WasmForceTierDownFunction(instance, fun.index);
assertTrue(%IsLiftoffFunction(f));

%WasmTierUpFunction(instance, fun.index);
assertTrue(%IsLiftoffFunction(f));

%WasmForceTierUpFunction(instance, fun.index);
assertFalse(%IsLiftoffFunction(f));
