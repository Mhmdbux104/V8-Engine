// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax -no-lazy-feedback-allocation
// Flags: --no-turbo-loop-peeling

function foo() {
  var func = new Function('n', 'return Math.trunc(n)');
  try {
    func('bar');
  } catch (e) {}
}

%PrepareFunctionForOptimization(foo);
foo();
%OptimizeFunctionOnNextCall(foo);
foo();
