// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --concurrent-inlining --opt

// BigInt.asIntN
{
  function test() {
    assertEquals(3n, BigInt.asUintN(64, 3n));
    assertEquals(15n, BigInt.asUintN(32, 15n));
    assertEquals(42n, BigInt.asUintN(16, 42n));
  };

  %PrepareFunctionForOptimization(test);
  test();
  test();
  test();
  %OptimizeFunctionOnNextCall(test);
  test();
  test();
}
