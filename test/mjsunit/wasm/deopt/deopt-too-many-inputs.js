// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --wasm-deopt

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

let builder = new WasmModuleBuilder();
let funcRefT = builder.addType(kSig_i_ii);

builder.addFunction("add", funcRefT)
  .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
  .exportFunc();
builder.addFunction("mul", funcRefT)
  .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Mul])
  .exportFunc();

let mainSig =
  makeSig([kWasmI32, wasmRefType(funcRefT)], [kWasmI32]);
builder.addFunction("main", mainSig)
  // These are too many locals on 32 bit platforms as we'd lower each i64 into
  // 2 i32s and then we'd have 80_000+ inputs to a FrameState while any
  // operation can "only" have 65535 inputs.
  // The compiler needs to detect this and not emit a FrameState and deopt but
  // instead use a call for the (non-inlined) slow path.
  .addLocals(kWasmI64, 40_000)
  .addBody([
    kExprI32Const, 12,
    kExprLocalGet, 0,
    kExprLocalGet, 1,
    kExprCallRef, funcRefT,
]).exportFunc();

let wasm = builder.instantiate().exports;
assertEquals(42, wasm.main(30, wasm.add));
%WasmTierUpFunction(wasm.main);
assertEquals(42, wasm.main(30, wasm.add));
if (%IsWasmTieringPredictable()) {
  assertTrue(%IsTurboFanFunction(wasm.main));
}
// On 32 bits this doesn't trigger a deopt as we don't emit a deopt due to too
// many inputs to the FrameState.
assertEquals(360, wasm.main(30, wasm.mul));
if (%IsWasmTieringPredictable()) {
  assertEquals(!%Is64Bit(), %IsTurboFanFunction(wasm.main));
}
