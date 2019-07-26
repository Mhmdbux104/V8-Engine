// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --no-always-opt
function Prepare(fn)
{
  // Train fn to BigInt64 feedback on arguments 1 & 2 and BigInt feedback on
  // arguments 3 & 4.
  %PrepareFunctionForOptimization(fn);
  for(let i = 0; i < 10; ++i) {
    fn(BigInt(i - 5), 2n ** BigInt(i), -(2n ** BigInt(i * 10)), 2n**100n + BigInt(i));
  }
  %OptimizeFunctionOnNextCall(fn);
  for(let i = 0; i < 10; ++i) {
    fn(BigInt(i - 5), 2n ** BigInt(i), -(2n ** BigInt(i * 10)), 2n**100n + BigInt(i));
  }
  assertOptimized(fn);
}

{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(12n, TestSpeculativeBigIntAdd64(3n, 9n));
  assertEquals(0n, TestSpeculativeBigIntAdd64(18n, -18n));
}

// Test deopt on lhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 100n + 1n, TestSpeculativeBigIntAdd64(2n ** 100n, 1n));
  assertUnoptimized(TestSpeculativeBigIntAdd64);
  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 100n + 1n, TestSpeculativeBigIntAdd64(2n ** 100n, 1n));
  assertOptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on rhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 100n + 1n, TestSpeculativeBigIntAdd64(1n, 2n ** 100n));
  assertUnoptimized(TestSpeculativeBigIntAdd64);
  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 100n + 1n, TestSpeculativeBigIntAdd64(1n, 2n ** 100n));
  assertOptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on Uint64Max lhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 64n + 1n,
    TestSpeculativeBigIntAdd64(BigInt.asUintN(64, -1n), 2n));
  assertUnoptimized(TestSpeculativeBigIntAdd64);
  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 64n + 1n,
    TestSpeculativeBigIntAdd64(BigInt.asUintN(64, -1n), 2n));
  assertOptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on Uint64Max rhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 64n + 1n,
    TestSpeculativeBigIntAdd64(2n, BigInt.asUintN(64, -1n)));
  assertUnoptimized(TestSpeculativeBigIntAdd64);
  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 64n + 1n,
    TestSpeculativeBigIntAdd64(2n, BigInt.asUintN(64, -1n)));
  assertOptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on overflow.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 63n, TestSpeculativeBigIntAdd64(2n ** 62n, 2n ** 62n));
  assertUnoptimized(TestSpeculativeBigIntAdd64);
  Prepare(TestSpeculativeBigIntAdd64);
  assertEquals(2n ** 63n, TestSpeculativeBigIntAdd64(2n ** 62n, 2n ** 62n));
  assertOptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on non-BigInt lhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertThrows(() => TestSpeculativeBigIntAdd64(42, 8n), TypeError);
  assertUnoptimized(TestSpeculativeBigIntAdd64);
}

// Test deopt on non-BigInt rhs.
{
  function TestSpeculativeBigIntAdd64(a, b) {
    return a + b;
  }

  Prepare(TestSpeculativeBigIntAdd64);
  assertThrows(() => TestSpeculativeBigIntAdd64(8n, 42), TypeError);
  assertUnoptimized(TestSpeculativeBigIntAdd64);
}
