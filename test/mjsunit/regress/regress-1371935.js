// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --no-always-turbofan

function f(a, b, c) {
  // CheckBigInt64 is required if the type of input is UnsignedBigInt64
  // because its value can be out of the range of SignedBigInt64.
  let t = BigInt.asUintN(64, a + b);
  return BigInt.asUintN(72, t + c);
}

%PrepareFunctionForOptimization(f);
f(9n, 2n, 1n);
%OptimizeFunctionOnNextCall(f);
assertEquals(2n ** 64n, f(1n, -2n, 1n));
