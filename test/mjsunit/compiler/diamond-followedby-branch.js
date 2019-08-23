// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Check that branch elimination works fine after replacing a redundant
// branch condition with a phi node.
function foo(cond) {
  var a = cond ? true : false;
  if (cond) {
    if (!a)
      %TurbofanStaticAssert(false);
  } else {
    if(a)
      %TurbofanStaticAssert(false);
  }
}

%PrepareFunctionForOptimization(foo);
foo(true); foo(false);
%OptimizeFunctionOnNextCall(foo);
foo(true); foo(false);


