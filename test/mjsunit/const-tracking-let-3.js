// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --no-always-turbofan --turbofan
// Flags: --allow-natives-syntax

let myConstant;  // Uninitialized!

function foo() {
  return myConstant;
}

%PrepareFunctionForOptimization(foo);
assertEquals(undefined, foo());

%OptimizeFunctionOnNextCall(foo);
assertEquals(undefined, foo());
assertOptimized(foo);

// Change myConstant.
myConstant = 43;
assertUnoptimized(foo);
assertEquals(43, foo());
