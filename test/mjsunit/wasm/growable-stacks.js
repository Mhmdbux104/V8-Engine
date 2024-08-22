// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --experimental-wasm-jspi
// Flags: --expose-gc --wasm-stack-switching-stack-size=4
// Flags: --liftoff-only --experimental-wasm-growable-stacks

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestStackGrow() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const call_stack_depth = 1 * 1024
  builder.addGlobal(kWasmI32, true).exportAs('depth');
  const numIntArgs = 10;
  const numTypes = Array(numIntArgs).fill(kWasmI32)
  var sig = makeSig(numTypes, numTypes);
  builder.addImport('m', 'import', sig);
  let sig_if = builder.addType(makeSig([], numTypes));
  builder.addFunction("deep_calc", sig)
    .addBody([
      // decrement global
      kExprGlobalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      // should we return?
      kExprGlobalSet, 0,
      kExprGlobalGet, 0,
      kExprIf, sig_if,
      // then
      kExprLocalGet, 9,
      kExprI32Const, 1,
      kExprI32Add,
      ...[...Array(numIntArgs - 1).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 1,
      // else
      kExprElse,
      ...[...Array(numIntArgs).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 0,
      kExprEnd
    ])
  builder.addFunction("test", makeSig([], numTypes))
    .addBody([
      // do stack expensive job
      ...[...Array(numIntArgs).keys()].map(i => [kExprI32Const, i]).flat(),
      kExprCallFunction, 1,
      ...Array(numIntArgs).fill(kExprDrop),
      // reload depth global
      ...wasmI32Const(call_stack_depth),
      kExprGlobalSet, 0,
      // do more stack expensive job
      // to check limits was updated properly on shrink
      ...[...Array(numIntArgs).keys()].map(i => [kExprI32Const, i]).flat(),
      kExprCallFunction, 1,
    ]).exportFunc();
  const js_import = new WebAssembly.Suspending((...args) => {
    return Promise.resolve(args)
  })
  const instance = builder.instantiate({ m: { import: js_import } });
  const wrapper = WebAssembly.promising(instance.exports.test);
  instance.exports.depth.value = call_stack_depth
  assertPromiseResult(
    wrapper(),
    r => {
      [110, 111, 112, 102, 103, 104, 105, 106, 107, 108].forEach(
        (v, i) => assertEquals(r[i], v)
      )
    }
  );
})();

(function TestStackGrowWithGCAndRefParams() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const call_stack_depth = 1 * 1024
  builder.addGlobal(kWasmI32, true).exportAs('depth');
  const numRefArgs = 10;
  const refTypes = Array(numRefArgs).fill(kWasmExternRef)
  var sig = makeSig(refTypes, refTypes);
  builder.addImport('m', 'import', sig);
  let sig_if = builder.addType(makeSig([], refTypes));
  builder.addFunction("deep_calc", sig)
    .addBody([
      // decrement global
      kExprGlobalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      // should we return?
      kExprGlobalSet, 0,
      kExprGlobalGet, 0,
      kExprIf, sig_if,
      // then
      ...[...Array(numRefArgs).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 1,
      // else
      kExprElse,
      ...[...Array(numRefArgs).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 0,
      kExprEnd
    ])
  builder.addFunction("test", makeSig([kWasmExternRef], refTypes))
    .addBody([
      // do stack expensive job
      ...[...Array(numRefArgs).keys()].map(i => [kExprLocalGet, 0]).flat(),
      kExprCallFunction, 1,
      ...Array(numRefArgs).fill(kExprDrop),
      // reload depth global
      ...wasmI32Const(call_stack_depth),
      kExprGlobalSet, 0,
      // do more stack expensive job
      // to check limits was updated properly on shrink
      ...[...Array(numRefArgs).keys()].map(i => [kExprLocalGet, 0]).flat(),
      kExprCallFunction, 1,
    ]).exportFunc();
  const js_import = new WebAssembly.Suspending((...args) => {
    gc();
    return Promise.resolve(args)
  })
  const instance = builder.instantiate({ m: { import: js_import } });
  const wrapper = WebAssembly.promising(instance.exports.test);
  instance.exports.depth.value = call_stack_depth
  const ref = {}
  assertPromiseResult(
    wrapper(ref),
    res => res.forEach(r => assertEquals(r, ref))
  );
})();

(function TestStackGrowHeavyFrame() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  const call_stack_depth = 10
  builder.addGlobal(kWasmI32, true).exportAs('depth');
  const numIntArgs = 10;
  const numTypes = Array(numIntArgs).fill(kWasmI32)
  var sig = makeSig(numTypes, numTypes);
  builder.addImport('m', 'import', sig);
  let sig_if = builder.addType(makeSig([], numTypes));
  builder.addFunction("deep_calc", sig)
    .addLocals(kWasmI32, 512) // make a frame bigger than 4kb
    .addBody([
      // decrement global
      kExprGlobalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      // should we return?
      kExprGlobalSet, 0,
      kExprGlobalGet, 0,
      kExprIf, sig_if,
      // then
      kExprLocalGet, 9,
      kExprI32Const, 1,
      kExprI32Add,
      ...[...Array(numIntArgs - 1).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 1,
      // else
      kExprElse,
      ...[...Array(numIntArgs).keys()].map(i => [kExprLocalGet, i]).flat(),
      kExprCallFunction, 0,
      kExprEnd
    ])
  builder.addFunction("test", makeSig([], numTypes))
    .addBody([
      // do stack expensive job
      ...[...Array(numIntArgs).keys()].map(i => [kExprI32Const, i + 1]).flat(),
      kExprCallFunction, 1,
      ...Array(numIntArgs).fill(kExprDrop),
      // reload depth global
      ...wasmI32Const(call_stack_depth),
      kExprGlobalSet, 0,
      // do more stack expensive job
      // to check limits was updated properly on shrink
      ...[...Array(numIntArgs).keys()].map(i => [kExprI32Const, i + 1]).flat(),
      kExprCallFunction, 1,
    ]).exportFunc();
  const js_import = new WebAssembly.Suspending((...args) => {
    return Promise.resolve(args)
  })
  const instance = builder.instantiate({ m: { import: js_import } });
  const wrapper = WebAssembly.promising(instance.exports.test);
  instance.exports.depth.value = call_stack_depth
  assertPromiseResult(
    wrapper(),
    r => {
      [3,4,5,6,7,8,9,10,11,1].forEach(
        (v, i) => assertEquals(r[i], v)
      )
    }
  );
})();

(function TestStackOverflow() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();
  builder.addFunction("test", kSig_i_v)
      .addBody([
          kExprCallFunction, 0
          ]).exportFunc();
  let instance = builder.instantiate();
  let wrapper = WebAssembly.promising(instance.exports.test);
  assertThrowsAsync(wrapper(), RangeError, /Maximum call stack size exceeded/);
})();

(function TestStackOverflowWithHeavyFrames() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();
  builder.addFunction("test", kSig_i_r)
      .addLocals(kWasmI32, 512) // make a frame bigger than 4kb
      .addBody([
          kExprLocalGet, 0,
          kExprCallFunction, 0
          ]).exportFunc();
  let instance = builder.instantiate();
  let wrapper = WebAssembly.promising(instance.exports.test);
  assertThrowsAsync(wrapper(), RangeError, /Maximum call stack size exceeded/);
})();
