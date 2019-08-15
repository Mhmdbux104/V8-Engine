// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Check that branch elimination works fine after replacing a redundant
// branch condition with a phi node.

function foo(cond) {
  // In this function, the second branch will be optimized in the early branch
  // elimination pass in LoadEliminationPhase. 
  var a = cond ? 1 : 2;
  var b = cond ? 10 : 20;
  return a + b;
}

%PrepareFunctionForOptimization(foo);
foo(true);
foo(false);
%OptimizeFunctionOnNextCall(foo);
assertEquals(foo(true), 11);
assertEquals(foo(false), 22);


function bar(cond) {
  // In this function, the second branch will be optimized in the later branch
  // elimination pass in LateOptimizationPhase. 
  var a = cond > 0 ? 1 : 2;
  var b = cond > 0 ? 10 : 20;
  return a + b;
}

%PrepareFunctionForOptimization(bar);
bar(1);
bar(-1);
%OptimizeFunctionOnNextCall(bar);
assertEquals(bar(1), 11);
assertEquals(bar(-1), 22);

