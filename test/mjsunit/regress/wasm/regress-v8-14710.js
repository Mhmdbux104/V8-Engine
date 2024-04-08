// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-stringref

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();

builder.addFunction("call_StringFromCodePoint", kSig_v_v).exportFunc().addBody([
  ...wasmI32Const(0x110000),  // too large code_point
  ...GCInstr(kExprStringFromCodePoint),
  kExprBr, 0,
]);

let i16_array = builder.addArray(kWasmI16, true);
let kSig_v_wii =
    makeSig([kWasmStringRef, kWasmI32, kWasmI32],
            []);
// Allocate an array and encode into it.
// (str, length, offset) -> str
builder.addFunction("call_StringEncodeWtf16Array", kSig_v_wii)
  .exportFunc()
  .addLocals(wasmRefNullType(i16_array), 1)
  .addLocals(kWasmI32, 1)
  .addBody([
    // Allocate buffer.
    kExprLocalGet, 1,
    kGCPrefix, kExprArrayNewDefault, i16_array,
    kExprLocalSet, 3,

    // Write buffer, store number of code units written.
    kExprLocalGet, 0,
    kExprLocalGet, 3,
    kExprLocalGet, 2,
    ...GCInstr(kExprStringEncodeWtf16Array),
    kExprLocalSet, 4,
  ]);

builder.addMemory(1, undefined);
builder.exportMemoryAs("memory");
let kSig_ii_wiii = makeSig(
    [kWasmStringRef, kWasmI32, kWasmI32, kWasmI32], [kWasmI32, kWasmI32]);
builder.addFunction("call_StringViewWtf8Encode", kSig_ii_wiii)
.exportFunc()
.addBody([
  kExprLocalGet, 0,
  ...GCInstr(kExprStringAsWtf8),
  kExprLocalGet, 1,
  kExprLocalGet, 2,
  kExprLocalGet, 3,
  ...GCInstr(kExprStringViewWtf8EncodeWtf8), 0
]);

const instance = builder.instantiate({}, {builtins: ["js-string"]});

assertTraps(
    /Invalid code point [0-9]+/,
    () => instance.exports.call_StringFromCodePoint());

let kString = 'This is a test string';
assertTraps(
    kTrapArrayOutOfBounds,
    () => instance.exports.call_StringEncodeWtf16Array(
        kString, kString.length, 1));

let memory = new Uint8Array(instance.exports.memory.buffer);
assertTraps(
    'memory access out of bounds',
    () => instance.exports.call_StringViewWtf8Encode(
        kString, memory.length, 0, 10));
