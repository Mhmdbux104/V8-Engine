// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load('test/mjsunit/wasm/wasm-constants.js');
load('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
builder.addMemory(256, undefined, false);
sig1 = makeSig([kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI64, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32], [kWasmI64]);
builder.addFunction(undefined, sig1)
  .addLocals({i64_count: 4})
  .addBody([
kExprI32Const, 0x00,
kExprI32Const, 0x00,
kExprI32StoreMem, 0x02, 0x00,
kExprI32Const, 0x00,
kExprIf, kWasmStmt,
  kExprEnd,
kExprI32Const, 0x00,
kExprIf, kWasmStmt,
  kExprLoop, kWasmStmt,
    kExprGetLocal, 0x11,
    kExprSetLocal, 0x11,
    kExprI32Const, 0x00,
    kExprI64UConvertI32,
    kExprI64Const, 0x01,
    kExprI64Add,
    kExprSetLocal, 0x13,
    kExprI32Const, 0x00,
    kExprI64SConvertI32,
    kExprI64Const, 0x01,
    kExprI64Add,
    kExprGetLocal, 0x11,
    kExprI64Const, 0x01,
    kExprI64Add,
    kExprTeeLocal, 0x12,
    kExprI64Const, 0x02,
    kExprI64ShrS,
    kExprTeeLocal, 0x11,
    kExprI32Const, 0x00,
    kExprI32LoadMem, 0x02, 0x00,
    kExprI64UConvertI32,
    kExprTeeLocal, 0x14,
    kExprI64Shl,
    kExprUnreachable,
    kExprEnd,
  kExprEnd,
kExprUnreachable,
]);
builder.instantiate();
