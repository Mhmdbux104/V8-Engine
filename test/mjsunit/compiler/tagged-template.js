// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Case One: the template is already initialized before compilation.
function tagged_function() {
  return "something";
}

function foo(b) {
  let a = tagged_function`hello ${b}`;
  return a + " " + b;
}

%PrepareFunctionForOptimization(foo);
foo();
foo();
%OptimizeFunctionOnNextCall(foo);
foo();

// Case Two: the template hasn't been initialized at the point we
// do optimized compile.
function bar(b) {
  if (b) {
    let a = tagged_function`initialized late ${b}`;
    b = a;
  }
  return b;
}

%PrepareFunctionForOptimization(bar);
bar();
bar();
%OptimizeFunctionOnNextCall(bar);
bar(true);
