// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Test variable index access to rest parameters
// with 2 elements.
(function testTwoRestParametersVariableIndex() {
  function g(...args) {
    let s = 0;
    for (let i = 0; i < args.length; ++i) s += args[i];
    return s;
  }

  function f(x, y) {
    return  g(x, y);
  }

  assertEquals(3, f(1, 2));
  assertEquals(3, f(2, 1));
  %OptimizeFunctionOnNextCall(f);
  assertEquals(3, f(1, 2));
  assertEquals(3, f(2, 1));
})();
