// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan --maglev

let a = 1;

function foo() {
  return a;
}

%PrepareFunctionForOptimization(foo);
assertEquals(1, foo());

%OptimizeFunctionOnNextCall(foo);
assertEquals(1, foo());
assertOptimized(foo);

// Tier up to Maglev.
const topLevel = %GetFunctionForCurrentFrame();
%PrepareFunctionForOptimization(topLevel);

// Need a back edge for OSR to happen:
for (let i = 0; i < 1; ++i) {
  %OptimizeOsr();
}

// Change what `a` is. This is executed in Maglev.
a = 2;

assertUnoptimized(foo);
assertEquals(2, foo());
