// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-shared

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

(function TestSharedInAnyRefToAbstractSubtype() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();
  let array = builder.addArray(kWasmI32, true, kNoSuperType, false, true);
  let struct = builder.addStruct(
      [makeField(kWasmI32, true)], kNoSuperType, false, true);
  builder.addFunction("newStruct", makeSig([kWasmI32], [wasmRefType(struct)]))
    .addBody([kExprLocalGet, 0, kGCPrefix, kExprStructNew, struct])
    .exportFunc();
  builder.addFunction("newArray", makeSig([kWasmI32], [wasmRefType(array)]))
    .addBody([kExprLocalGet, 0, kGCPrefix, kExprArrayNewDefault, array])
    .exportFunc();

  let testInstructions = [
    ["refTest", kExprRefTest],
    ["refTestNull", kExprRefTestNull],
  ];
  let castInstructions = [
    ["refCast", kExprRefCast],
    ["refCastNull", kExprRefCastNull],
  ];
  let types = [
    ["Eq", kEqRefCode],
    ["Array", kArrayRefCode],
    ["Struct", kStructRefCode],
  ];

  for (let [typeName, typeCode] of types) {
    for (let [instName, instruction] of testInstructions) {
      builder.addFunction(`${instName}${typeName}`,
        makeSig([kWasmAnyRef], [kWasmI32]))
      .exportFunc()
      .addBody([
        kExprLocalGet, 0,
        kGCPrefix, instruction, typeCode,
      ]);
    }
    for (let [instName, instruction] of castInstructions) {
      builder.addFunction(`${instName}${typeName}`,
        makeSig([kWasmAnyRef], []))
      .exportFunc()
      .addBody([
        kExprLocalGet, 0,
        kGCPrefix, instruction, typeCode,
        kExprDrop,
      ]);
    }
  }

  let wasm = builder.instantiate().exports;
  let sharedStruct = wasm.newStruct(42);
  let sharedArray = wasm.newArray(42);
  assertEquals(0, wasm.refTestEq(sharedStruct));
  assertEquals(0, wasm.refTestEq(sharedArray));
  assertEquals(0, wasm.refTestArray(sharedStruct));
  assertEquals(0, wasm.refTestArray(sharedArray));
  assertEquals(0, wasm.refTestStruct(sharedStruct));
  assertEquals(0, wasm.refTestStruct(sharedArray));
  assertEquals(0, wasm.refTestNullEq(sharedStruct));
  assertEquals(0, wasm.refTestNullEq(sharedArray));
  assertEquals(0, wasm.refTestNullArray(sharedStruct));
  assertEquals(0, wasm.refTestNullArray(sharedArray));
  assertEquals(0, wasm.refTestNullStruct(sharedStruct));
  assertEquals(0, wasm.refTestNullStruct(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastEq(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastEq(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastArray(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastArray(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastStruct(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastStruct(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullEq(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullEq(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullArray(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullArray(sharedArray));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullStruct(sharedStruct));
  assertTraps(kTrapIllegalCast, () => wasm.refCastNullStruct(sharedArray));
})();
