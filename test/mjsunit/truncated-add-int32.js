// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --turbofan --turbofan-enable-int32inputs-feedback

// Basic test.
(function() {
  function foo(a,b) {
    return (a + b) & 0xffffffff;
  }

  // Optimize function with int32 inputs feedback.
  %PrepareFunctionForOptimization(foo);
  assertEquals(0x7ffffffe, foo(0x3fffffff, 0x3fffffff));
  assertEquals(0x7ffffffe, foo(0x3fffffff, 0x3fffffff));
  %OptimizeFunctionOnNextCall(foo);

  // We shouldn't deopt if the inputs are smis,
  assertEquals(3, foo(1, 2));
  assertTrue(isOptimized(foo));
  // ... nor int32.
  assertEquals(0x40000000, foo(0x3fffffff, 1));
  assertTrue(isOptimized(foo));

  // Don't deopt even if we used INT32_MIN and INT32_MAx
  assertEquals(-1, foo(-0x80000000, 0x7fffffff));
  assertTrue(isOptimized(foo));

  // Don't deopt in -0s.
  assertEquals(0, foo(-0, -0));
  assertTrue(isOptimized(foo));

  // We should deopt if one of the values is a float.
  assertEquals(5, foo(4.2, 1));
  assertTrue(isUnoptimized(foo));
})();

// Check that we deopt if inputs are int64, but larger than int32.
(function() {
  function foo(a,b) {
    return (a + b) & 0xffffffff;
  }

  // Optimize function with int32 inputs feedback.
  %PrepareFunctionForOptimization(foo);
  assertEquals(0x7ffffffe, foo(0x3fffffff, 0x3fffffff));
  assertEquals(0x7ffffffe, foo(0x3fffffff, 0x3fffffff));
  %OptimizeFunctionOnNextCall(foo);

  assertEquals(0x40000000, foo(0x3fffffff, 1));
  assertTrue(isOptimized(foo));

  // We should deopt if one input > INT32_MAX
  assertEquals(-2147483647, foo(1, 0x80000000));
  assertTrue(isUnoptimized(foo));
})();
