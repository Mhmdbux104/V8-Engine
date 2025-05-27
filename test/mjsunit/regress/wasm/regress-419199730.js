// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --liftoff --wasm-turboshaft --wasm-dynamic-tiering

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const body = [
  kExprF32Const, 0x00, 0x00, 0xf9, 0xff,  // Some non-canonical quiet NaN.
  kExprLocalGet, 0,                       // local 0 --> i32 0
  kExprF32ReinterpretI32,                 // convert to f32 0.0
  kExprF32Sub,                            // NaN - 0.0
  kExprI32ReinterpretF32                  // return as i32
];
const builder = new WasmModuleBuilder();
builder.addFunction('F32NanSub', kSig_i_i).addBody(body).exportFunc();
builder.addFunction('F32NanSubOpt', kSig_i_i).addBody(body).exportFunc();
const {F32NanSub, F32NanSubOpt} = builder.instantiate().exports;

const result1 = F32NanSub(0);
assertTrue(%IsLiftoffFunction(F32NanSub));
const result2 = F32NanSubOpt(0);
assertTrue(%IsLiftoffFunction(F32NanSubOpt));
assertEquals(result1, result2);

// Now tier up F32NanSubOpt.
const start = performance.now();
while(%IsLiftoffFunction(F32NanSubOpt)) {
  if (performance.now() - start > 30000) {
    throw new Error('tier up not finished after 30 seconds');
  }
  assertEquals(result1, F32NanSubOpt(0));
}

const result3 = F32NanSubOpt(0);
assertEquals(result1, result3);
