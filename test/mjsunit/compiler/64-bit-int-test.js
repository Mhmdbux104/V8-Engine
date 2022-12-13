// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises basic fast API calls and enables fuzzing of this
// functionality.

// Flags: --turbo-fast-api-calls --expose-fast-api --allow-natives-syntax --turbofan
// --always-turbofan is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-turbofan
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0

const fast_c_api = new d8.test.FastCAPI();

// ---------- Test external pointer passing -----------

function get_small_int64() {
  return fast_c_api.get_small_int64();
}

%PrepareFunctionForOptimization(get_small_int64);
const int = get_small_int64();
console.log(int);
%OptimizeFunctionOnNextCall(get_small_int64);
const int_two = get_small_int64();
console.log(int_two);
