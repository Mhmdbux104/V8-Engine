// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev --no-always-turbofan

function simpleAnd(a, b) {
  return a & b;
}
%PrepareFunctionForOptimization(simpleAnd);

assertEquals(1, simpleAnd(1, 3));

%OptimizeMaglevOnNextCall(simpleAnd);

assertEquals(1, simpleAnd(1, 3));
assertEquals(5, simpleAnd(21, 13));
assertEquals(9, simpleAnd(-5, 13));
assertEquals(-6, simpleAnd(-2, -5));

assertTrue(isMaglevved(simpleAnd));

// Deopt if the input is not a Smi.
assertEquals(0, simpleAnd(2147483648, 1));
assertFalse(isMaglevved(simpleAnd));

function simpleOr(a, b) {
  return a | b;
}
%PrepareFunctionForOptimization(simpleOr);

assertEquals(3, simpleOr(1, 3));

%OptimizeMaglevOnNextCall(simpleOr);

assertEquals(3, simpleOr(1, 3));
assertEquals(29, simpleOr(21, 13));
assertEquals(-14, simpleOr(-14, -32));
assertEquals(-9, simpleOr(55, -11));

assertTrue(isMaglevved(simpleOr));

// Deopt if the input is not a Smi.
assertEquals(-2147483647, simpleOr(2147483648, 1));
assertFalse(isMaglevved(simpleOr));
