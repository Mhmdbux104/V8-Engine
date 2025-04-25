// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --turbolev --no-always-turbofan

const constantForAnd = 11;

function andWithConstant(a) {
  return a & constantForAnd;
}
%PrepareFunctionForOptimization(andWithConstant);

assertEquals(3, andWithConstant(55));

%OptimizeFunctionOnNextCall(andWithConstant);

assertEquals(3, andWithConstant(55));
assertEquals(8, andWithConstant(-52));

assertOptimized(andWithConstant);

// Deopt if the input is not a Smi.
assertEquals(0, andWithConstant(2147483648));

assertUnoptimized(andWithConstant);

const constantForOr = 21;

function orWithConstant(a) {
  return constantForOr | a;
}
%PrepareFunctionForOptimization(orWithConstant);

assertEquals(405, orWithConstant(400));

%OptimizeFunctionOnNextCall(orWithConstant);

assertEquals(405, orWithConstant(400));
assertEquals(-9, orWithConstant(-29));

assertOptimized(orWithConstant);

// Deopt if the input is not a Smi.
assertEquals(-2147483627, orWithConstant(2147483648));
assertUnoptimized(orWithConstant);
