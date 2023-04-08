// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
function foo () {
  try {
    [] = true;
  } catch (e) {
    return e;
  }
}

%PrepareFunctionForOptimization(foo);
let error1 = foo();
%OptimizeFunctionOnNextCall(foo);
let error2 = foo();

assertEquals(error1.message, error2.message)
