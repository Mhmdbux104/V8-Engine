// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev

function andWithConstant(a) {
  return a & 11;
}
%PrepareFunctionForOptimization(andWithConstant);

assertEquals(3, andWithConstant(55));

%OptimizeMaglevOnNextCall(andWithConstant);

assertEquals(3, andWithConstant(55));
assertEquals(8, andWithConstant(-52));

assertTrue(isMaglevved(andWithConstant));

// Deopt if the input is not a Smi.
assertEquals(0, andWithConstant(2147483648));
assertFalse(isMaglevved(andWithConstant));

function simpleOr(a) {
  return 21 | a;
}
%PrepareFunctionForOptimization(simpleOr);

assertEquals(405, simpleOr(400));

%OptimizeMaglevOnNextCall(simpleOr);

assertEquals(405, simpleOr(400));
assertEquals(-9, simpleOr(-29));

assertTrue(isMaglevved(simpleOr));

// Deopt if the input is not a Smi.
assertEquals(-2147483627, simpleOr(2147483648));
assertFalse(isMaglevved(simpleOr));
