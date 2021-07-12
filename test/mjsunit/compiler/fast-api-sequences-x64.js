// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file adds x64 specific tests to the ones in fast-api-sequence.js.

// Flags: --turbo-fast-api-calls --allow-natives-syntax --opt
// --always-opt is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-opt
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0

const fast_c_api = new d8.test.FastCAPI();

assertTrue(fast_c_api.supports_fp_params);

(function () {
  const max_safe_float = 2 ** 24 - 1;
  const add_all_result = -42 + 45 +
    Number.MIN_SAFE_INTEGER + Number.MAX_SAFE_INTEGER +
    max_safe_float * 0.5 + Math.PI;
  const arr = [-42, 45,
  Number.MIN_SAFE_INTEGER, Number.MAX_SAFE_INTEGER,
  max_safe_float * 0.5, Math.PI];


  function add_all_sequence(arg) {
    return fast_c_api.add_all_sequence(false /* should_fallback */, arg);
  }

  %PrepareFunctionForOptimization(add_all_sequence);
  assertEquals(add_all_result, add_all_sequence(arr));
  %OptimizeFunctionOnNextCall(add_all_sequence);

  // Test that regular call hits the fast path.
  fast_c_api.reset_counts();
  assertEquals(add_all_result, add_all_sequence(arr));
  assertOptimized(add_all_sequence);
  assertEquals(1, fast_c_api.fast_call_count());
  assertEquals(0, fast_c_api.slow_call_count());
})();

const max_safe_as_bigint = BigInt(Number.MAX_SAFE_INTEGER);
(function () {
  // This also implies 64-bit int support.
  function int64_test(should_fallback = false) {
    let typed_array = new BigInt64Array([-42n, 1n, max_safe_as_bigint]);
    return fast_c_api.add_all_int64_typed_array(false /* should_fallback */,
      typed_array);
  }
  const expected = BigInt.asIntN(64, -42n + 1n + max_safe_as_bigint);

  %PrepareFunctionForOptimization(int64_test);
  let result = int64_test();
  assertEquals(expected, BigInt(result));

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(int64_test);
  result = int64_test();
  assertEquals(expected, BigInt(result));
  assertOptimized(int64_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();

(function () {
  // This also implies 64-bit int support.
  function uint64_test(should_fallback = false) {
    let typed_array = new BigUint64Array([max_safe_as_bigint, 1n, 2n]);
    return fast_c_api.add_all_uint64_typed_array(false /* should_fallback */,
      typed_array);
  }
  const expected = BigInt.asUintN(64, max_safe_as_bigint + 1n + 2n);

  %PrepareFunctionForOptimization(uint64_test);
  let result = uint64_test();
  assertEquals(expected, BigInt(result));

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(uint64_test);
  result = uint64_test();
  assertEquals(expected, BigInt(result));
  assertOptimized(uint64_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();
