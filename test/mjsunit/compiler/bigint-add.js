// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --no-always-opt
{
  let a = 0n;
  a = 3n;

  function TestAdd() {
    let sum = 0n;

    for (let i = 0; i < 3; ++i) {
      sum = a + sum;
    }

    return sum;
  }

  %PrepareFunctionForOptimization(TestAdd);
  TestAdd();
  TestAdd();
  %OptimizeFunctionOnNextCall(TestAdd);
  TestAdd();
  TestAdd();
}

{
  function TestAdd(a, b) {
    return BigInt.asUintN(50, b + (b + 12n) + a);
  }

  %PrepareFunctionForOptimization(TestAdd);
  TestAdd(-32n, 2n ** 100n);
  TestAdd(31n, 2n ** 90n + 50n);
  %OptimizeFunctionOnNextCall(TestAdd);
  TestAdd(30n, 2n ** 70n + 60n);
  assertOptimized(TestAdd);
  assertEquals(30n, TestAdd(2n, 8n));
}
