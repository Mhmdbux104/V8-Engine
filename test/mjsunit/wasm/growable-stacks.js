// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --experimental-wasm-jspi
// Flags: --expose-gc --wasm-stack-switching-stack-size=4
// Flags: --liftoff-only

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestStackGrow() {
    print(arguments.callee.name);
    const builder = new WasmModuleBuilder();
    const call_stack_depth = 1 * 1024
    builder.addGlobal(kWasmI32, true).exportAs('depth');
    builder.addImport('m', 'import', kSig_i_r);
    builder.addFunction("deep_calc", kSig_i_r)
        .addBody([
            // decrement global
            kExprGlobalGet, 0,
            kExprI32Const, 1,
            kExprI32Sub,
            // should we return?
            kExprGlobalSet, 0,
            kExprGlobalGet, 0,
            kExprIf, kWasmI32,
            // then
              kExprLocalGet, 0,
              kExprCallFunction, 1,
            // else
            kExprElse,
              kExprLocalGet, 0,
              kExprCallFunction, 0,
            kExprEnd
            ])
    builder.addFunction("test", kSig_i_r)
      .addBody([
        // do stack expensive job
        kExprLocalGet, 0,
        kExprCallFunction, 1,
        // reload depth global
        ...wasmI32Const(call_stack_depth),
        kExprGlobalSet, 0,
        // do more stack expensive job
        // to check limits was updated properly on shrink
        kExprLocalGet, 0,
        kExprCallFunction, 1,
        kExprI32Add
      ]).exportFunc();
    const js_import = new WebAssembly.Suspending(() => Promise.resolve(42))
    const instance = builder.instantiate({m: {import: js_import}});
    const wrapper = WebAssembly.promising(instance.exports.test);
    instance.exports.depth.value = call_stack_depth
    assertPromiseResult(wrapper(), r => assertEquals(84, r));
  })();
