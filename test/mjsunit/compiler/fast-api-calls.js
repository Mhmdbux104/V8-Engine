// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises basic fast call functionality and is mostly
// there to allow fuzzing of this functionality.

// Flags: --turbo-fast-api-calls --allow-natives-syntax --opt
// --always-opt is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-opt
const fast_c_api = new d8.test.fast_c_api();

const max_safe_float = 2**24 - 1;
let result = -42 + 45;
if (fast_c_api.supports_fp_params) {
  result += (Number.MIN_SAFE_INTEGER + Number.MAX_SAFE_INTEGER +
    max_safe_float * 0.5 + Math.PI);
}
function foo(should_fallback = false) {
  // `add_all` has the following signature:
  // double add_all(bool /*should_fallback*/, int32_t, uint32_t,
  //   int64_t, uint64_t, float, double)
  return fast_c_api.add_all(should_fallback,
    -42, 45, Number.MIN_SAFE_INTEGER, Number.MAX_SAFE_INTEGER,
    max_safe_float * 0.5, Math.PI);
}

%PrepareFunctionForOptimization(foo);
assertEquals(result, foo());
%OptimizeFunctionOnNextCall(foo);

// Test that regular call hits the fast path.
fast_c_api.reset_counts();
assertEquals(result, foo());
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(0, fast_c_api.slow_call_count());

// Test fallback to slow path.
fast_c_api.reset_counts();
assertEquals(result, foo(true));
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(1, fast_c_api.slow_call_count());

// Test that no fallback hits the fast path again.
fast_c_api.reset_counts();
assertEquals(result, foo());
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(0, fast_c_api.slow_call_count());
