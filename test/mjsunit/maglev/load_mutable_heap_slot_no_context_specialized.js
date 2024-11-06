// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-always-turbofan
// Flags: --script-context-mutable-heap-number
// Flags: --no-maglev-function-context-specialization

let x = 42;

(function() {
  function foo() {
    return x + 1;
  }
  %PrepareFunctionForOptimization(foo);
  assertEquals(foo(), 43);
  assertEquals(foo(), 43);
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(), 43);
  assertOptimized(foo);

  // No deopt.
  x = 4;
  assertEquals(foo(), 5);
  assertOptimized(foo);

  // No deopt due to transition to MutableHeapNumber cell.
  x = 4.2;
  assertOptimized(foo);

  // It will eargely deopt due to + feedback.
  assertEquals(foo(), 5.2);
  assertUnoptimized(foo);

  // Optimize again.
  %OptimizeMaglevOnNextCall(foo);
  assertEquals(foo(), 5.2);
  assertOptimized(foo);

  // It should be allocating a new HeapNumber in every load.
  assertEquals(foo(), 5.2);

  // It shouldn't deopt.
  x = {};
  assertOptimized(foo);
})();
