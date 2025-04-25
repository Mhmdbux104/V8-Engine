// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev --no-always-turbofan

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

function orWithConstant(a) {
  return 21 | a;
}
%PrepareFunctionForOptimization(orWithConstant);

assertEquals(405, orWithConstant(400));

%OptimizeMaglevOnNextCall(orWithConstant);

assertEquals(405, orWithConstant(400));
assertEquals(-9, orWithConstant(-29));

assertTrue(isMaglevved(orWithConstant));

// Deopt if the input is not a Smi.
assertEquals(-2147483627, orWithConstant(2147483648));
assertFalse(isMaglevved(orWithConstant));
