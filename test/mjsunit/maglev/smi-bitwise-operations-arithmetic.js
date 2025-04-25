// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev --no-always-turbofan

function andAndAdd(a, b) {
  return (a & b) + 1;
}
%PrepareFunctionForOptimization(andAndAdd);

assertEquals(2, andAndAdd(1, 3));

%OptimizeMaglevOnNextCall(andAndAdd);

assertEquals(2, andAndAdd(1, 3));
assertEquals(6, andAndAdd(21, 13));
assertEquals(10, andAndAdd(-5, 13));
assertEquals(-5, andAndAdd(-2, -5));

assertTrue(isMaglevved(andAndAdd));

// Deopt if the input is not a Smi.
assertEquals(1, andAndAdd(2147483648, 1));
assertFalse(isMaglevved(andAndAdd));

function orAndAdd(a, b) {
  return (a | b) + 1;
}
%PrepareFunctionForOptimization(orAndAdd);

assertEquals(4, orAndAdd(1, 3));

%OptimizeMaglevOnNextCall(orAndAdd);

assertEquals(4, orAndAdd(1, 3));
assertEquals(30, orAndAdd(21, 13));
assertEquals(-13, orAndAdd(-14, -32));
assertEquals(-8, orAndAdd(55, -11));

assertTrue(isMaglevved(orAndAdd));

// Deopt if the input is not a Smi.
assertEquals(-2147483646, orAndAdd(2147483648, 1));
assertFalse(isMaglevved(orAndAdd));
