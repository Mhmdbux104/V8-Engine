// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --opt --allow-natives-syntax --no-always-opt

function foo(n) {
  try {
    let v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v | 1;
      v = i;
    }

    v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v ^ 1;
      v = i;
    }

    v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v & 1;
      v = i;
    }

    v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v << 1;
      v = i;
    }

    v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v >> 1;
      v = i;
    }

    v = 0;
    for (let i = 0n; i < n; ++i) {
      v = v >>> 1;
      v = i;
    }

  }
  catch (e) {
    return 1;
  }
  return 0;
}

%PrepareFunctionForOptimization(foo);
assertEquals(foo(1n), 0);
%OptimizeFunctionOnNextCall(foo);
assertEquals(foo(1n), 0);
assertOptimized(foo);
%PrepareFunctionForOptimization(foo);
assertEquals(foo(2n), 1);
%OptimizeFunctionOnNextCall(foo);
assertEquals(foo(1n), 0);
assertOptimized(foo);
assertEquals(foo(2n), 1);
assertOptimized(foo);
