// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function foo(x) {
  return x.v ^ (3 << 29);
}

const value = 1 << 29;
let obj = {v: 3};
obj.v = value;

%PrepareFunctionForOptimization(foo);
const result_i = foo(obj);

%OptimizeFunctionOnNextCall(foo);
const result_c = foo(obj);

assertEquals(result_i, result_c);
