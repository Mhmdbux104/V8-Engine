// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const obj = { a: 42 };

function boom() {
  throw "boom";
}

function bar(x) {
  try {
    boom();
    ++i;
  } catch(_) {
    %TurbofanStaticAssert(x.a == 42);
    return x.a;
  }
}

function foo() {
  return bar(obj);
}

%PrepareFunctionForOptimization(foo);
%PrepareFunctionForOptimization(bar);

foo();
foo();
%OptimizeFunctionOnNextCall(foo);
foo();
