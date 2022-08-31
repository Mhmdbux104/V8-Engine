// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --no-always-turbofan

(function OptimizeAndTestAsUintN() {
  function f(x) {
    // 18446744073709551615n = 2n ** 64n - 1n
    // Will be lowerd to Int64Constant(-1) in simplified lowering.
    let y = BigInt.asUintN(64, 18446744073709551615n);
    try {
      return x + y;
    } catch(_) {
      return y;
    }
  }

  %PrepareFunctionForOptimization(f);
  assertEquals(2n ** 64n, f(1n));
  assertEquals(2n ** 64n + 1n, f(2n));
  %OptimizeFunctionOnNextCall(f);
  assertEquals(2n ** 64n, f(1n));
  assertOptimized(f);
  // Should be rematerialized to 2n ** 64n - 1n in deoptimization.
  assertEquals(2n ** 64n - 1n, f(0));
  if (%Is64Bit()) {
    assertUnoptimized(f);
  }
})();

(function OptimizeAndTestAsIntN() {
  function f(x) {
    // Will be lowerd to Int64Constant(-1) in simplified lowering.
    let y = BigInt.asIntN(64, -1n);
    try {
      return x + y;
    } catch (_) {
      return y;
    }
  }

  %PrepareFunctionForOptimization(f);
  assertEquals(0n, f(1n));
  assertEquals(1n, f(2n));
  %OptimizeFunctionOnNextCall(f);
  assertEquals(0n, f(1n));
  assertOptimized(f);
  // Should be rematerialized to -1n in deoptimization.
  assertEquals(-1n, f(0));
  if (%Is64Bit()) {
    assertUnoptimized(f);
  }
})();
