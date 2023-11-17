// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan --no-always-sparkplug

class A {}

var origA = A;

function foo() {
  return new A();
}

%PrepareFunctionForOptimization(foo);
foo();

%OptimizeFunctionOnNextCall(foo);
var o1 = foo();
assertOptimized(foo);
assertTrue(o1 instanceof A);

// Change what A is.
var newACalled = false;
A = function() { newACalled = true; }

assertUnoptimized(foo);
var o2 = foo();
assertFalse(o2 instanceof origA);
assertTrue(o2 instanceof A);
assertTrue(newACalled);
