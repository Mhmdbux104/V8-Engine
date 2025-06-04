// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-liftoff

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestInlinedMemcpyUnreachableInCFG() {
  let builder = new WasmModuleBuilder();
  builder.addMemory(1, 1);
  let tag = builder.addTag(kSig_v_v);
  let callee = builder.addFunction("callee", kSig_v_v).addBody([
    kExprUnreachable,
  ]);
  builder.addFunction("main", makeSig([kWasmI32], []))
    .addBody([
        kExprCallFunction, callee.index,
        kExprLocalGet, 0,
        kExprLocalGet, 0,
        kExprI32Const, 0,
        kNumericPrefix, kExprMemoryCopy, 0, 0,
    ])
    .exportFunc();

  let wasm = builder.instantiate().exports;
  try {
    wasm.main(0);
  } catch(e) {
    assertMatches(/RuntimeError: unreachable/, e.stack);
  }
})();
