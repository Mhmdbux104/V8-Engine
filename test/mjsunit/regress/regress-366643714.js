// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls --expose-fast-api --allow-natives-syntax --turbofan
// --always-turbofan is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-turbofan
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0 --fuzzing

const __v_4 = new d8.test.FastCAPI();
function __f_1(__v_9, __v_10) {
  return __v_4.enforce_range_compare_i32(__v_9, __v_10, __v_10);
}
%PrepareFunctionForOptimization(__f_1);
try {
  __f_1();
} catch (e) {
}
%OptimizeFunctionOnNextCall(__f_1);
assertThrows(() => __f_1(false, 2 ** 32 + 1));
