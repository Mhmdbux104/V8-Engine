// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --no-always-turbofan

(function OptimizeAndTest() {
  function ShiftRight(a, b) {
    return a >> b;
  }
  %PrepareFunctionForOptimization(ShiftRight);
  assertEquals(0n, ShiftRight(0n, 42n));
  assertEquals(-42n, ShiftRight(-42n, 0n));
  assertEquals(-3n, ShiftRight(-5n, 1n));
  assertEquals(0n, ShiftRight(42n, 2n ** 64n));
  assertEquals(-1n, ShiftRight(-42n, 64n));
  assertEquals(-1n, ShiftRight(-42n, 2n ** 64n));

  %OptimizeFunctionOnNextCall(ShiftRight);
  assertEquals(0n, ShiftRight(0n, 42n));
  assertEquals(-42n, ShiftRight(-42n, 0n));
  assertEquals(-3n, ShiftRight(-5n, 1n));
  assertEquals(0n, ShiftRight(42n, 2n ** 64n));
  assertEquals(-1n, ShiftRight(-42n, 64n));
  assertEquals(-1n, ShiftRight(-42n, 2n ** 64n));
  assertOptimized(ShiftRight);

  assertThrows(() => ShiftRight(1n, -(2n ** 30n)), RangeError);
  assertUnoptimized(ShiftRight);
})();

(function OptimizeAndTest() {
  function ShiftRightByPositive(a) {
    return BigInt.asIntN(62, BigInt.asUintN(64, a) >> 42n);
  }
  %PrepareFunctionForOptimization(ShiftRightByPositive);
  assertEquals(0n, ShiftRightByPositive(0n));

  %OptimizeFunctionOnNextCall(ShiftRightByPositive);
  assertEquals(0n, ShiftRightByPositive(42n));
  assertEquals(4194303n, ShiftRightByPositive(-42n));
  assertEquals(2n ** 20n, ShiftRightByPositive(1n + 2n ** 62n));
  assertEquals(3145727n, ShiftRightByPositive(-1n - 2n ** 62n - 2n ** 64n));
  assertOptimized(ShiftRightByPositive);

  assertThrows(() => ShiftRightByPositive(0), TypeError);
  assertUnoptimized(ShiftRightByPositive);
})();

(function OptimizeAndTest() {
  function ShiftRightByNegative(a) {
    return BigInt.asIntN(62, BigInt.asUintN(64, a) >> -42n);
  }
  %PrepareFunctionForOptimization(ShiftRightByNegative);
  assertEquals(0n, ShiftRightByNegative(0n));

  %OptimizeFunctionOnNextCall(ShiftRightByNegative);
  assertEquals(0n, ShiftRightByNegative(0n));
  assertEquals(2n ** 42n, ShiftRightByNegative(1n));
  assertEquals(2n ** 42n, ShiftRightByNegative(1n + 2n ** 62n));
  assertEquals(-(2n ** 42n), ShiftRightByNegative(-1n - 2n ** 64n));
  assertOptimized(ShiftRightByNegative);

  assertThrows(() => ShiftRightByNegative(0), TypeError);
  assertUnoptimized(ShiftRightByNegative);
})();

(function OptimizeAndTest() {
  function ShiftRightBy64(a) {
    return BigInt.asIntN(62, BigInt.asUintN(64, a) >> 64n);
  }
  %PrepareFunctionForOptimization(ShiftRightBy64);
  assertEquals(0n, ShiftRightBy64(0n));

  %OptimizeFunctionOnNextCall(ShiftRightBy64);
  assertEquals(0n, ShiftRightBy64(0n));
  assertEquals(0n, ShiftRightBy64(1n));
  assertEquals(0n, ShiftRightBy64(1n + 2n ** 62n));
  assertEquals(0n, ShiftRightBy64(-1n - 2n ** 64n));
  assertOptimized(ShiftRightBy64);

  assertThrows(() => ShiftRightBy64(0), TypeError);
  assertUnoptimized(ShiftRightBy64);
})();

(function OptimizeAndTest() {
  function ShiftRightByLarge(a) {
    return BigInt.asIntN(62, BigInt.asIntN(64, a) >> 2n ** 64n);
  }
  %PrepareFunctionForOptimization(ShiftRightByLarge);
  assertEquals(0n, ShiftRightByLarge(0n));

  %OptimizeFunctionOnNextCall(ShiftRightByLarge);
  assertEquals(0n, ShiftRightByLarge(0n));
  assertEquals(-1n, ShiftRightByLarge(-1n));
  assertEquals(0n, ShiftRightByLarge(1n + 2n ** 62n));
  assertEquals(-1n, ShiftRightByLarge(-1n - 2n ** 64n));
  assertOptimized(ShiftRightByLarge);

  assertThrows(() => ShiftRightByLarge(0), TypeError);
  assertUnoptimized(ShiftRightByLarge);
})();
