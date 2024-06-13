// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --expose-gc --no-always-turbofan --turbofan
// Flags: --harmony-struct

var S = new SharedStructType(['field']);

var foo = (function () {
  var v1 = new S();

  // Create Class field type
  var v0 = {};
  Object.defineProperty(v0, "x", {
    value: v1,
    enumerable: true
  });

  // Capture the type in an opt function
  function foo(x) {
    return x.x.x !== 1;
  }
  %PrepareFunctionForOptimization(foo);
  foo(v0);
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(foo(v0));
  assertOptimized(foo);
  return foo;
})();

assertOptimized(foo);
gc();
assertUnoptimized(foo);
assertFalse(foo({x:{x:1}}));
