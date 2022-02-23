// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

function f(i, j) {
  var x = 1;
  var y = 2;
  if (i) {
    x = y;
    if (j) {
      x = 3
    }
  }
  return x;
}

%PrepareFunctionForOptimization(f);
assertEquals(f(false, true), 1);

%OptimizeMaglevOnNextCall(f);
assertEquals(f(false, false), 1);
assertEquals(f(true, false), 2);
assertEquals(f(true, true), 3);
