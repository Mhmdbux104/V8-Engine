// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let

let myConstant = 42;

function foo() {
  return myConstant;
}

%PrepareFunctionForOptimization(foo);
foo();

%OptimizeFunctionOnNextCall(foo);
assertTrue(42, foo());

// Change myConstant.
myConstant = 43;
// FIXME: assert it was deoptimized.

assertTrue(43, foo());
