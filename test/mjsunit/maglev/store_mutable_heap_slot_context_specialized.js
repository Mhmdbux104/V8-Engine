// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-always-turbofan
// Flags: --script-context-mutable-heap-number
// Flags: --maglev-function-context-specialization

let x = 42;

(function() {
  function foo(a) {
    x = a;
    return x;
  }
  // It should optimize load as constant.
  %PrepareFunctionForOptimization(foo);
  assertEquals(foo(42), 42);
  assertEquals(foo(42), 42);
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(42), 42);
  assertOptimized(foo);

  // Deopt.
  x = 4;
  assertUnoptimized(foo);

  // It should optimize as Smi store.
  assertEquals(foo(5), 5);
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(5), 5);
  assertOptimized(foo);

  // Deopt.
  x = 4.2;
  assertUnoptimized(foo);

  // It should optimize as Double store.
  assertEquals(foo(5.2), 5.2);
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(5.2), 5.2);
  assertOptimized(foo);

  // Deopt.
  x = null;
  assertUnoptimized(foo);

  // It should optimize generically and not add any dependency.
  assertEquals(foo(1), 1);
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(1), 1);
  assertOptimized(foo);

  // It shouldn't deopt.
  x = {};
  assertOptimized(foo);
})();
