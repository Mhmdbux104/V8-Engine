// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboshaft-trace-emitted --no-liftoff

d8.file.execute("test/mjsunit/mjsunit.js");
d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function TestConstFoldingRefIsNull() {
  print("TestConstFoldingRefIsNull"); // CHECK-LABEL: TestConstFoldingRefIsNull
  let builder = new WasmModuleBuilder();
  // CHECK-LABEL: === Phase V8.TFTurboshaftWasmOptimize ===
  // CHECK-DAG: [[Const_0:[0-9]+]] => Constant()[word32: 0]
  // CHECK-DAG: [[Const_11:[0-9]+]] => Constant()[word32: 11]
  // CHECK: Return(#[[Const_0]], #[[Const_11]])[0]
  // CHECK-LABEL: === Phase V8.TFTurboshaftWasmDeadCodeElimination ===
  builder.addFunction("main", makeSig([], [kWasmI32]))
    .addBody([
      kExprRefNull, kExternRefCode,
      kGCPrefix, kExprRefCastNull, kNullExternRefCode,
      kExprRefIsNull,
      kExprI32Const, 10,
      kExprI32Add,
    ])
    .exportFunc();

  let instance = builder.instantiate({});
  assertEquals(11, instance.exports.main());
})();
