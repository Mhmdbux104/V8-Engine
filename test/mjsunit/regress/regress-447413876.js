// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --efficiency-mode

const o = {};
function f5() {
  // The inner array returns a HeapNumber with value 0.0, which triggers the
  // bug in the outer array.
  return o[Array(([0.1, 0])[1], 268435439)];
}

%PrepareFunctionForOptimization(f5);
f5();
f5();
%OptimizeMaglevOnNextCall(f5);
f5();
