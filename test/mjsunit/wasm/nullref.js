// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm --experimental-wasm-anyref --expose-gc --experimental-wasm-eh

load('test/mjsunit/wasm/wasm-module-builder.js');

(function testNullRefIdentityFunction() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addFunction('nullRef', kSig_n_n)
      .addBody([kExprLocalGet, 0])
      .exportFunc();
  builder.addFunction('anyRef', kSig_r_n)
      .addBody([kExprLocalGet, 0])
      .exportFunc();
  builder.addFunction('funcRef', kSig_a_n)
      .addBody([kExprLocalGet, 0])
      .exportFunc();
  builder.addFunction('exnRef', kSig_e_n)
      .addBody([kExprLocalGet, 0])
      .exportFunc();

  const instance = builder.instantiate();

  assertThrows(() => instance.exports.nullRef(a => a), TypeError);
  assertThrows(() => instance.exports.nullRef(print), TypeError);
  assertThrows(() => instance.exports.nullRef({'hello': 'world'}), TypeError);
  assertSame(null, instance.exports.nullRef(null));
  assertSame(null, instance.exports.anyRef(null));
  assertSame(null, instance.exports.funcRef(null));
  assertSame(null, instance.exports.exnRef(null));
})();

(function testNullRefFromAnyRefFail() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_r);
  builder.addFunction('main', sig_index)
      .addBody([kExprLocalGet, 0])
      .exportFunc();

  assertThrows(() => builder.instantiate().exports.main, WebAssembly.CompileError);
})();

(function testNullRefFromFuncRefFail() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_a);
  builder.addFunction('main', sig_index)
      .addBody([kExprLocalGet, 0])
      .exportFunc();

  assertThrows(() => builder.instantiate().exports.main, WebAssembly.CompileError);
})();

(function testNullRefFromExnRefFail() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_e);
  builder.addFunction('main', sig_index)
      .addBody([kExprLocalGet, 0])
      .exportFunc();

  assertThrows(() => builder.instantiate().exports.main, WebAssembly.CompileError);
})();

(function testNullRefDefaultValue() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_v);
  builder.addFunction('main', sig_index)
      .addLocals({nullref_count: 1})
      .addBody([kExprLocalGet, 0])
      .exportFunc();

  const main = builder.instantiate().exports.main;
  assertEquals(null, main());
})();

(function testAssignNullRefToNullRefLocal() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_n);
  builder.addFunction('main', sig_index)
      .addBody([kExprRefNull, kExprLocalSet, 0, kExprLocalGet, 0])
      .exportFunc();

  const main = builder.instantiate().exports.main;
  assertEquals(null, main(null));
})();

(function testImplicitReturnNullRefAsNullRef() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_v);
  builder.addFunction('main', sig_index).addBody([kExprRefNull]).exportFunc();

  const main = builder.instantiate().exports.main;
  assertEquals(null, main());
})();

(function testExplicitReturnNullRefAsNullRef() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const sig_index = builder.addType(kSig_n_v);
  builder.addFunction('main', sig_index)
      .addBody([kExprRefNull, kExprReturn])
      .exportFunc();

  const main = builder.instantiate().exports.main;
  assertEquals(null, main());
})();
