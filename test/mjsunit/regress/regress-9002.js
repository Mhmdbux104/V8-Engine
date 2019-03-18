// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --no-always-opt

function f() {
  return 42;
}

function g() {
  return 52;
}

%NeverOptimizeFunction(f);
%OptimizeFunctionOnNextCall(g);

function foo(cond) {
  let func;
  if (cond) {
    func = f;
  } else {
    func = g;
  }
  func();
}

foo(true);
foo(false);
%OptimizeFunctionOnNextCall(foo);
foo(true);
foo(false);
assertUnoptimized(f);
assertOptimized(g);
