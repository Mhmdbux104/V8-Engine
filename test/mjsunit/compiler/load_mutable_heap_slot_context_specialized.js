// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --turbofan --no-always-turbofan
// Flags: --script-context-mutable-heap-number

let x = 42;

(function() {
  function foo() {
    return x + 1;
  }
  // It should optimize load as constant.
  %PrepareFunctionForOptimization(foo);
  assertEquals(foo(), 43);
  assertEquals(foo(), 43);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(foo(), 43);
  assertOptimized(foo);

  // Deopt.
  x = 4;
  assertUnoptimized(foo);

  // It should optimize as Smi load.
  assertEquals(foo(), 5);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(foo(), 5);
  assertOptimized(foo);

  // Deopt.
  x = 4.2;
  assertUnoptimized(foo);

  // It should optimize as Double load.
  assertEquals(foo(), 5.2);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(foo(), 5.2);
  assertOptimized(foo);

  // Deopt.
  x = null;
  assertUnoptimized(foo);

  // It should optimize generically and not add any dependency.
  assertEquals(foo(), 1);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(foo(), 1);
  assertOptimized(foo);

  // It shouldn't deopt.
  x = {};
  assertOptimized(foo);
})();
