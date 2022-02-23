// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

function f(x) {
  if (x < 0) return -1;
  return 1;
}

%PrepareFunctionForOptimization(f);
assertEquals(f(-2), -1);
assertEquals(f(0), 1);
assertEquals(f(2), 1);

%OptimizeMaglevOnNextCall(f);
assertEquals(f(-2), -1);
assertEquals(f(0), 1);
assertEquals(f(2), 1);
