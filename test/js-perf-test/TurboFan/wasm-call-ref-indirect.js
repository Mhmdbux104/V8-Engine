// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * Note: The wasm module builder is not available for performance tests.
 * To change the wasm code, switch the use_module_builder flag to true, update
 * the code and run it using d8. It will print the bytes that then have to be
 * updated for the !use_module_builder path.
 */
let use_module_builder = false;
if (use_module_builder) {
  d8.file.execute('../../mjsunit/wasm/wasm-module-builder.js');
}

(function() {
  // Extra module for having an imported wasm function.
  const calleeImportedWasm = (function() {
    if (use_module_builder) {
      let builder = new WasmModuleBuilder();
      builder.addFunction('calleeImportedWasm',
          makeSig([kWasmI32], [kWasmI32]))
        .addBody([
          kExprLocalGet, 0,
          kExprI32Const, 1,
          kExprI32Add,
        ])
        .exportFunc();
      print('=== Import module ===');
      print(builder.toBuffer());
      return builder.instantiate({});

    } else {
      return new WebAssembly.Instance(new WebAssembly.Module(new Uint8Array([
        0, 97, 115, 109, 1, 0, 0, 0, 1, 6, 1, 96, 1, 127, 1, 127, 3, 2, 1, 0, 7,
        22, 1, 18, 99, 97, 108, 108, 101, 101, 73, 109, 112, 111, 114, 116, 101,
        100, 87, 97, 115, 109, 0, 0, 10, 9, 1, 7, 0, 32, 0, 65, 1, 106, 11, 0,
        28, 4, 110, 97, 109, 101, 1, 21, 1, 0, 18, 99, 97, 108, 108, 101, 101,
        73, 109, 112, 111, 114, 116, 101, 100, 87, 97, 115, 109
      ])), {});
    }
  })().exports.calleeImportedWasm;

  // Compile and instantiate wasm.
  let instance;
  const calleeImportedJs = (a) => a + 1;
  const imports = {m: {calleeImportedJs, calleeImportedWasm}};

  if (use_module_builder) {
    let builder = new WasmModuleBuilder();
    let sig = builder.addType(makeSig([kWasmI32], [kWasmI32]));
    let funcArray = builder.addArray(kWasmFuncRef, true);
    let funcTable = builder.addTable(kWasmFuncRef, 3, 3);
    let globalFuncArray = builder.addGlobal(wasmRefType(funcArray), true, [
      kExprRefFunc, 0, // calleeJsImported
      kExprRefFunc, 1, // calleeWasmImported
      kExprRefFunc, 2, // calleeWasm
      kGCPrefix, kExprArrayNewFixed,  funcArray, 3,
    ]);
    let calleeJsImported = builder.addImport('m', 'calleeImportedJs', sig);
    let calleeWasmImported = builder.addImport('m', 'calleeImportedWasm', sig);
    let calleeWasm = builder.addFunction('calleeWasm', sig)
      .addBody([
        kExprLocalGet, 0,
        kExprI32Const, 1,
        kExprI32Add,
      ])
      .exportFunc();

      assertEquals(0, calleeJsImported);
      assertEquals(1, calleeWasmImported);
      assertEquals(2, calleeWasm.index);

    // The functions' offsets in the table / array.
    let calleeImportedJsOffset = 0;
    let caleeImportedWasmOffset = 1;
    let calleeWasmOffset = 2;
    for (let [name, targetOffset] of [
        ["ImportedJs", calleeImportedJsOffset],
        ["ImportedWasm", caleeImportedWasmOffset],
        ["Wasm", calleeWasmOffset]]) {
      builder.addFunction(`callRefArray${name}`,
          makeSig([kWasmI32], [kWasmI32]))
        .addLocals(kWasmI32, 1)  // result
        .addLocals(wasmRefType(funcArray), 1)
        .addBody([
          // local[2] = global[0]
          kExprGlobalGet, globalFuncArray.index,
          kExprLocalSet, 2,
          kExprLoop, kWasmVoid,
            // local[1] = local[1] + local[2][targetOffset](local[0])
            kExprLocalGet, 1,
            kExprLocalGet, 0,
            kExprLocalGet, 2,
            kExprI32Const, targetOffset,
            kGCPrefix, kExprArrayGet, funcArray,
            kGCPrefix, kExprRefCast, sig,
            kExprCallRef, sig,
            kExprI32Add,
            kExprLocalSet, 1,
            // if (--local[0] != 0) continue;
            kExprLocalGet, 0,
            kExprI32Const, 1,
            kExprI32Sub,
            kExprLocalTee, 0,
            kExprBrIf, 0,
          kExprEnd,
          // return local[1];
          kExprLocalGet, 1,
        ])
        .exportFunc();

      builder.addFunction(`callRefTable${name}`,
        makeSig([kWasmI32], [kWasmI32]))
      .addLocals(kWasmI32, 1)  // result
      .addLocals(wasmRefType(funcArray), 1)
      .addBody([
        kExprLoop, kWasmVoid,
          // local[1] = local[1] + table[targetOffset](local[0])
          kExprLocalGet, 1,
          kExprLocalGet, 0,
          kExprI32Const, targetOffset,
          kExprTableGet, funcTable.index,
          kGCPrefix, kExprRefCast, sig,
          kExprCallRef, sig,
          kExprI32Add,
          kExprLocalSet, 1,
          // if (--local[0] != 0) continue;
          kExprLocalGet, 0,
          kExprI32Const, 1,
          kExprI32Sub,
          kExprLocalTee, 0,
          kExprBrIf, 0,
        kExprEnd,
        // return local[1];
        kExprLocalGet, 1,
      ])
      .exportFunc();

      builder.addFunction(`callIndirect${name}`,
          makeSig([kWasmI32], [kWasmI32]))
        .addLocals(kWasmI32, 1)  // result
        .addLocals(wasmRefType(funcArray), 1)
        .addBody([
          kExprLoop, kWasmVoid,
            // local[1] = local[1] + call_indirect[funcTable](local[0], targetOffset)
            kExprLocalGet, 1,
            kExprLocalGet, 0,
            kExprI32Const, targetOffset,
            kExprCallIndirect, sig, funcTable.index,
            kExprI32Add,
            kExprLocalSet, 1,
            // if (--local[0] != 0) continue;
            kExprLocalGet, 0,
            kExprI32Const, 1,
            kExprI32Sub,
            kExprLocalTee, 0,
            kExprBrIf, 0,
          kExprEnd,
          // return local[1];
          kExprLocalGet, 1,
        ])
        .exportFunc();
    }

    builder.addActiveElementSegment(
      funcTable.index, wasmI32Const(0),
      [[kExprRefFunc, calleeJsImported],
       [kExprRefFunc, calleeWasmImported],
       [kExprRefFunc, calleeWasm.index]],
      funcTable.type);

    print('=== Main module ===');
    print(builder.toBuffer());
    instance = builder.instantiate(imports);
  } else {
    instance = new WebAssembly.Instance(new WebAssembly.Module(new Uint8Array([
      0, 97, 115, 109, 1, 0, 0, 0, 1, 56, 11, 96, 1, 127, 1, 127, 80, 0, 94,
      112, 1, 96, 1, 127, 1, 127, 96, 1, 127, 1, 127, 96, 1, 127, 1, 127, 96, 1,
      127, 1, 127, 96, 1, 127, 1, 127, 96, 1, 127, 1, 127, 96, 1, 127, 1, 127,
      96, 1, 127, 1, 127, 96, 1, 127, 1, 127, 2, 45, 2, 1, 109, 16, 99, 97, 108,
      108, 101, 101, 73, 109, 112, 111, 114, 116, 101, 100, 74, 115, 0, 0, 1,
      109, 18, 99, 97, 108, 108, 101, 101, 73, 109, 112, 111, 114, 116, 101,
      100, 87, 97, 115, 109, 0, 0, 3, 11, 10, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 4,
      5, 1, 112, 1, 3, 3, 6, 15, 1, 100, 1, 1, 210, 0, 210, 1, 210, 2, 251, 8,
      1, 3, 11, 7, 227, 1, 10, 10, 99, 97, 108, 108, 101, 101, 87, 97, 115, 109,
      0, 2, 22, 99, 97, 108, 108, 82, 101, 102, 65, 114, 114, 97, 121, 73, 109,
      112, 111, 114, 116, 101, 100, 74, 115, 0, 3, 22, 99, 97, 108, 108, 82,
      101, 102, 84, 97, 98, 108, 101, 73, 109, 112, 111, 114, 116, 101, 100, 74,
      115, 0, 4, 22, 99, 97, 108, 108, 73, 110, 100, 105, 114, 101, 99, 116, 73,
      109, 112, 111, 114, 116, 101, 100, 74, 115, 0, 5, 24, 99, 97, 108, 108,
      82, 101, 102, 65, 114, 114, 97, 121, 73, 109, 112, 111, 114, 116, 101,
      100, 87, 97, 115, 109, 0, 6, 24, 99, 97, 108, 108, 82, 101, 102, 84, 97,
      98, 108, 101, 73, 109, 112, 111, 114, 116, 101, 100, 87, 97, 115, 109, 0,
      7, 24, 99, 97, 108, 108, 73, 110, 100, 105, 114, 101, 99, 116, 73, 109,
      112, 111, 114, 116, 101, 100, 87, 97, 115, 109, 0, 8, 16, 99, 97, 108,
      108, 82, 101, 102, 65, 114, 114, 97, 121, 87, 97, 115, 109, 0, 9, 16, 99,
      97, 108, 108, 82, 101, 102, 84, 97, 98, 108, 101, 87, 97, 115, 109, 0, 10,
      16, 99, 97, 108, 108, 73, 110, 100, 105, 114, 101, 99, 116, 87, 97, 115,
      109, 0, 11, 9, 17, 1, 6, 0, 65, 0, 11, 112, 3, 210, 0, 11, 210, 1, 11,
      210, 2, 11, 10, 232, 2, 10, 7, 0, 32, 0, 65, 1, 106, 11, 44, 2, 1, 127, 1,
      100, 1, 35, 0, 33, 2, 3, 64, 32, 1, 32, 0, 32, 2, 65, 0, 251, 11, 1, 251,
      22, 0, 20, 0, 106, 33, 1, 32, 0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11,
      37, 2, 1, 127, 1, 100, 1, 3, 64, 32, 1, 32, 0, 65, 0, 37, 0, 251, 22, 0,
      20, 0, 106, 33, 1, 32, 0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 33, 2,
      1, 127, 1, 100, 1, 3, 64, 32, 1, 32, 0, 65, 0, 17, 0, 0, 106, 33, 1, 32,
      0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 44, 2, 1, 127, 1, 100, 1, 35,
      0, 33, 2, 3, 64, 32, 1, 32, 0, 32, 2, 65, 1, 251, 11, 1, 251, 22, 0, 20,
      0, 106, 33, 1, 32, 0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 37, 2, 1,
      127, 1, 100, 1, 3, 64, 32, 1, 32, 0, 65, 1, 37, 0, 251, 22, 0, 20, 0, 106,
      33, 1, 32, 0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 33, 2, 1, 127, 1,
      100, 1, 3, 64, 32, 1, 32, 0, 65, 1, 17, 0, 0, 106, 33, 1, 32, 0, 65, 1,
      107, 34, 0, 13, 0, 11, 32, 1, 11, 44, 2, 1, 127, 1, 100, 1, 35, 0, 33, 2,
      3, 64, 32, 1, 32, 0, 32, 2, 65, 2, 251, 11, 1, 251, 22, 0, 20, 0, 106, 33,
      1, 32, 0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 37, 2, 1, 127, 1, 100,
      1, 3, 64, 32, 1, 32, 0, 65, 2, 37, 0, 251, 22, 0, 20, 0, 106, 33, 1, 32,
      0, 65, 1, 107, 34, 0, 13, 0, 11, 32, 1, 11, 33, 2, 1, 127, 1, 100, 1, 3,
      64, 32, 1, 32, 0, 65, 2, 17, 0, 0, 106, 33, 1, 32, 0, 65, 1, 107, 34, 0,
      13, 0, 11, 32, 1, 11, 0, 225, 1, 4, 110, 97, 109, 101, 1, 217, 1, 10, 2,
      10, 99, 97, 108, 108, 101, 101, 87, 97, 115, 109, 3, 22, 99, 97, 108, 108,
      82, 101, 102, 65, 114, 114, 97, 121, 73, 109, 112, 111, 114, 116, 101,
      100, 74, 115, 4, 22, 99, 97, 108, 108, 82, 101, 102, 84, 97, 98, 108, 101,
      73, 109, 112, 111, 114, 116, 101, 100, 74, 115, 5, 22, 99, 97, 108, 108,
      73, 110, 100, 105, 114, 101, 99, 116, 73, 109, 112, 111, 114, 116, 101,
      100, 74, 115, 6, 24, 99, 97, 108, 108, 82, 101, 102, 65, 114, 114, 97,
      121, 73, 109, 112, 111, 114, 116, 101, 100, 87, 97, 115, 109, 7, 24, 99,
      97, 108, 108, 82, 101, 102, 84, 97, 98, 108, 101, 73, 109, 112, 111, 114,
      116, 101, 100, 87, 97, 115, 109, 8, 24, 99, 97, 108, 108, 73, 110, 100,
      105, 114, 101, 99, 116, 73, 109, 112, 111, 114, 116, 101, 100, 87, 97,
      115, 109, 9, 16, 99, 97, 108, 108, 82, 101, 102, 65, 114, 114, 97, 121,
      87, 97, 115, 109, 10, 16, 99, 97, 108, 108, 82, 101, 102, 84, 97, 98, 108,
      101, 87, 97, 115, 109, 11, 16, 99, 97, 108, 108, 73, 110, 100, 105, 114,
      101, 99, 116, 87, 97, 115, 109
    ])), imports);
  }

  let wasm = instance.exports;

  let iterations = 1000;
  // expected = 1 + 2 + ... + iterations + (1 * iterations)
  let expected = (iterations + 1) * iterations / 2 + iterations;

  let benchmarks = [
    function WarmupDummy() {},
    function CallRefArrayImportedJs() {
      assertEquals(expected, wasm.callRefArrayImportedJs(iterations));
    },
    function CallRefArrayImportedWasm() {
      assertEquals(expected, wasm.callRefArrayImportedWasm(iterations));
    },
    function CallRefArrayWasm() {
      assertEquals(expected, wasm.callRefArrayWasm(iterations));
    },
    function CallRefTableImportedJs() {
      assertEquals(expected, wasm.callRefTableImportedJs(iterations));
    },
    function CallRefTableImportedWasm() {
      assertEquals(expected, wasm.callRefTableImportedWasm(iterations));
    },
    function CallRefTableWasm() {
      assertEquals(expected, wasm.callRefTableWasm(iterations));
    },
    function CallIndirectImportedJs() {
      assertEquals(expected, wasm.callIndirectImportedJs(iterations));
    },
    function CallIndirectImportedWasm() {
      assertEquals(expected, wasm.callIndirectImportedWasm(iterations));
    },
    function CallIndirectWasm() {
      assertEquals(expected, wasm.callIndirectWasm(iterations));
    },
  ];

  for (let fct of benchmarks) {
    createSuite(fct.name, 100, fct);
  }
})();
