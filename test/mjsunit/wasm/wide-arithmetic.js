// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-wide-arithmetic

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

var builder = new WasmModuleBuilder();

let ll = Array(2).fill(kWasmI64);
let lll = Array(3).fill(kWasmI64);
let llll = Array(4).fill(kWasmI64);
let sig_ll_ll = makeSig(ll, ll);
let sig_ll_lll = makeSig(lll, ll);
let sig_ll_llll = makeSig(llll, ll);

const TEST_ADD = true;
const TEST_SUB = true;
const TEST_MUL = true;

if (TEST_ADD) {

builder.addFunction("add_wide", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 1,
  kNumericPrefix, kExprI64AddWide,
]);

builder.addFunction("add3_wide", sig_ll_lll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 1,
  kExprLocalGet, 2,
  kNumericPrefix, kExprI64Add3Wide,
]);

builder.addFunction("add128", sig_ll_llll).exportFunc().addBody([
  kExprLocalGet, 0, kExprLocalGet, 1,
  kExprLocalGet, 2, kExprLocalGet, 3,
  kNumericPrefix, kExprI64Add128,
]);

builder.addFunction("add128_polyfill", sig_ll_llll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 2,
  kNumericPrefix, kExprI64AddWide,
  kExprLocalGet, 1,
  kExprLocalGet, 3,
  kNumericPrefix, kExprI64Add3Wide,
  kExprDrop,
]);

builder.addFunction("add128_fallback", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprI64Const, 0,
  kExprLocalGet, 1,
  kExprI64Const, 0,
  kNumericPrefix, kExprI64Add128,
]);

}  // TEST_ADD

if (TEST_SUB) {

builder.addFunction("sub_wide", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 1,
  kNumericPrefix, kExprI64SubWide,
]);

builder.addFunction("sub128", sig_ll_llll).exportFunc().addBody([
  kExprLocalGet, 0, kExprLocalGet, 1,
  kExprLocalGet, 2, kExprLocalGet, 3,
  kNumericPrefix, kExprI64Sub128,
]);

builder.addFunction("sub128_fallback", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprI64Const, 0,
  kExprLocalGet, 1,
  kExprI64Const, 0,
  kNumericPrefix, kExprI64Sub128,
]);

}  // TEST_SUB

if (TEST_MUL) {

builder.addFunction("mul_wide_s", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 1,
  kNumericPrefix, kExprI64MulWideS,
]);

builder.addFunction("mul_wide_u", sig_ll_ll).exportFunc().addBody([
  kExprLocalGet, 0,
  kExprLocalGet, 1,
  kNumericPrefix, kExprI64MulWideU,
]);

}  // TEST_MUL

let wasm = builder.instantiate().exports;
function i64(x) { return BigInt.asIntN(64, x); }
function h(x) { return `0x${x.toString(16)}`; }

let inputs = [0n, 1n, 2n, 0x7FFF_FFFF_FFFF_FFFFn, 0xFFFF_FFFF_FFFF_FFFFn];
if (TEST_MUL) {
  print("Testing multiplication");
  for (let a of inputs) {
    for (let b of inputs) {
      let prod_s = i64(a) * i64(b);
      let prod_u = a * b;
      let result_s = wasm.mul_wide_s(a, b);
      let result_u = wasm.mul_wide_u(a, b);
      assertEquals(i64(prod_s), result_s[0]);
      assertEquals(i64(prod_s >> 64n), result_s[1]);
      assertEquals(i64(prod_u), result_u[0]);
      assertEquals(i64(prod_u >> 64n), result_u[1]);
    }
  }
}

inputs = [0n, 1n, 0x8000_0000_0000_0000n, 0xFFFF_FFFF_FFFF_FFFFn];
if (TEST_SUB) {
  print("Testing subtraction");
  for (let a of inputs) {
    for (let b of inputs) {
      let diff = a - b;
      let diff_low = i64(diff);
      let borrow = diff < 0 ? 1n : 0n;
      let result = wasm.sub_wide(a, b);
      assertEquals(diff_low, result[0]);
      assertEquals(borrow, result[1]);
      let result128_fallback = wasm.sub128_fallback(a, b);
      assertEquals(diff_low, result128_fallback[0]);
      assertEquals(i64(0n - borrow), result128_fallback[1]);
      for (let c of inputs) {
        for (let d of inputs) {
          let diff128 = (a + (b << 64n)) - (c + (d << 64n));
          let diff128_low = i64(diff128);
          let diff128_high = i64(diff128 >> 64n);
          let result128 = wasm.sub128(a, b, c, d);
          assertEquals(diff128_low, result128[0]);
          assertEquals(diff128_high, result128[1]);
        }
      }
    }
  }
}

if (TEST_ADD) {
  print("Testing addition");
  for (let a of inputs) {
    for (let b of inputs) {
      let sum2 = a + b;
      let sum2_low = i64(sum2);
      let sum2_high = sum2 >> 64n;
      let result2 = wasm.add_wide(a, b);
      assertEquals(sum2_low, result2[0]);
      assertEquals(sum2_high, result2[1]);
      let result128_fallback = wasm.add128_fallback(a, b);
      assertEquals(sum2_low, result128_fallback[0]);
      assertEquals(sum2_high, result128_fallback[1]);
      for (let c of inputs) {
        let sum3 = a + b + c;
        let result3 = wasm.add3_wide(a, b, c);
        assertEquals(i64(sum3), result3[0]);
        assertEquals(sum3 >> 64n, result3[1]);
        for (let d of inputs) {
          let sum128 = a + (b << 64n) + c + (d << 64n);
          let sum128_low = i64(sum128);
          let sum128_high = i64(sum128 >> 64n);
          let result128_poly = wasm.add128_polyfill(a, b, c, d);
          //console.log(`[${h(a)}, ${h(b)}, ${h(c)}, ${h(d)}] -> [${h(sum128_low)}, ${h(sum128_high)}] but gave [${h(result128_poly[0])}, ${h(result128_poly[1])}]`);
          assertEquals(sum128_low, result128_poly[0]);
          assertEquals(sum128_high, result128_poly[1]);
          let result128 = wasm.add128(a, b, c, d);
          //let n = [a, b, c, d].map(x => x.toString(16)).join(", ");
          assertEquals(sum128_low, result128[0]);
          assertEquals(sum128_high, result128[1]);
        }
      }
    }
  }
}
