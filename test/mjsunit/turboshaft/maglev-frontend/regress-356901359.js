// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboshaft-from-maglev --turbofan
// Flags: --no-always-turbofan

function foo(a, b) {
  return a == b;
}

%PrepareFunctionForOptimization(foo);
assertEquals(false, foo(1, true));

%OptimizeFunctionOnNextCall(foo);
assertEquals(false, foo(1, true));
assertOptimized(foo);

// Passing non-boolean non-number to {foo} will make it deopt.
assertEquals(true, foo());
assertUnoptimized(foo);
