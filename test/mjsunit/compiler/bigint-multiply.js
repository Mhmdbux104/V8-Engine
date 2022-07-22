// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --no-always-turbofan

function TestMultiply(a, b) {
  return a * b;
}

function OptimizeAndTest(fn) {
  %PrepareFunctionForOptimization(fn);
  const r1 = fn(3n, 4n);
  assertEquals(r1, 12n);
  const r2 = fn(5n, 6n);
  assertEquals(r2, 30n);
  %OptimizeFunctionOnNextCall(fn);
  fn(7n, 8n);
  assertOptimized(fn);
  fn(7, 8);
  assertUnoptimized(fn);
}

OptimizeAndTest(TestMultiply);
