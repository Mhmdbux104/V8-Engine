// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbolev --turbolev-escape-analysis

function baz(deopt) {
  if (deopt) {
    bar.arguments[0][2] += 17.4;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, deopt) {
  o[2] = 12.7;
  baz(deopt);
}

function foo(arg, deopt) {
  let x = [ 0.5, 1.5, arg ];
  bar(x, deopt);
  return x[2];
}

%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(foo);
assertEquals(12.7, foo(13.6, false));
assertEquals(12.7, foo(13.6, false));

%OptimizeFunctionOnNextCall(foo);
assertEquals(12.7, foo(13.6, false));
assertOptimized(foo);

assertEquals(12.7+17.4, foo(13.6, true));
assertUnoptimized(foo);
