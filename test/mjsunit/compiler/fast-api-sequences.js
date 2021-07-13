// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises sequences support for  fast API calls.

// Flags: --turbo-fast-api-calls --allow-natives-syntax --opt
// --always-opt is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-opt
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0

const fast_c_api = new d8.test.FastCAPI();

// ----------- add_all_sequence -----------
// `add_all_sequence` has the following signature:
// double add_all_sequence(bool /*should_fallback*/, Local<Array>)

(function () {
  function add_all_sequence(arg) {
    return fast_c_api.add_all_sequence(false /* should_fallback */, arg);
  }

  %PrepareFunctionForOptimization(add_all_sequence);
  assertEquals(3, add_all_sequence([-42, 45]));
  %OptimizeFunctionOnNextCall(add_all_sequence);

  assertEquals(3, add_all_sequence([-42, 45]));

  // Smi only test - regular call hits the fast path.
  fast_c_api.reset_counts();
  assertEquals(3, add_all_sequence([-42, 45]));
  assertOptimized(add_all_sequence);
  assertEquals(1, fast_c_api.fast_call_count());
  assertEquals(0, fast_c_api.slow_call_count());
})();

(function () {
  function add_all_sequence_mismatch(arg) {
    return fast_c_api.add_all_sequence(false /*should_fallback*/, arg);
  }

  %PrepareFunctionForOptimization(add_all_sequence_mismatch);
  add_all_sequence_mismatch();
  %OptimizeFunctionOnNextCall(add_all_sequence_mismatch);

  // Test that passing non-array arguments falls down the slow path.
  fast_c_api.reset_counts();
  assertThrows(() => add_all_sequence_mismatch(42));
  assertOptimized(add_all_sequence_mismatch);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());

  fast_c_api.reset_counts();
  assertThrows(() => add_all_sequence_mismatch({}));
  assertOptimized(add_all_sequence_mismatch);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());

  fast_c_api.reset_counts();
  assertThrows(() => add_all_sequence_mismatch('string'));
  assertOptimized(add_all_sequence_mismatch);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());

  fast_c_api.reset_counts();
  assertThrows(() => add_all_sequence_mismatch(Symbol()));
  assertOptimized(add_all_sequence_mismatch);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());
})();

//----------- Test function overloads with same arity. -----------
//Only overloads between JSArray and TypedArray are supported

// Test with TypedArray.
(function () {
  function overloaded_test(should_fallback = false) {
    let typed_array = new Uint32Array([1, 2, 3]);
    return fast_c_api.add_all_overload(false /* should_fallback */,
        typed_array);
  }

  %PrepareFunctionForOptimization(overloaded_test);
  let result = overloaded_test();
  assertEquals(6, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(overloaded_test);
  result = overloaded_test();
  assertEquals(6, result);
  assertOptimized(overloaded_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();

// Mismatched TypedArray.
(function () {
  function overloaded_test(should_fallback = false) {
    let typed_array = new Float32Array([1.1, 2.2, 3.3]);
    return fast_c_api.add_all_overload(false /* should_fallback */,
        typed_array);
  }

  %PrepareFunctionForOptimization(overloaded_test);
  let result = overloaded_test();
  assertEquals(0, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(overloaded_test);
  result = overloaded_test();
  assertEquals(0, result);
  assertOptimized(overloaded_test);
  assertEquals(0, fast_c_api.fast_call_count());
})();

// Test with JSArray.
(function () {
  function overloaded_test(should_fallback = false) {
    let js_array = [26, -6, 42];
    return fast_c_api.add_all_overload(false /* should_fallback */, js_array);
  }

  %PrepareFunctionForOptimization(overloaded_test);
  let result = overloaded_test();
  assertEquals(62, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(overloaded_test);
  result = overloaded_test();
  assertEquals(62, result);
  assertOptimized(overloaded_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();

// Test function overloads with undefined.
(function () {
  function overloaded_test(should_fallback = false) {
    return fast_c_api.add_all_overload(false /* should_fallback */, undefined);
  }

  %PrepareFunctionForOptimization(overloaded_test);
  assertEquals(0, overloaded_test());

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(overloaded_test);
  assertEquals(0, overloaded_test());
  assertOptimized(overloaded_test);
  assertEquals(0, fast_c_api.fast_call_count());
})();

// Test function with invalid overloads.
(function () {
  function overloaded_test(should_fallback = false) {
    return fast_c_api.add_all_invalid_overload(false /* should_fallback */,
      [26, -6, 42]);
  }

  %PrepareFunctionForOptimization(overloaded_test);
  result = overloaded_test();
  assertEquals(62, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(overloaded_test);
  result = overloaded_test();
  assertEquals(62, result);
  // Here we deopt because with this invalid overload:
  // - add_all_int_invalid_func(Receiver, Bool, Int32, Options)
  // - add_all_seq_c_func(Receiver, Bool, JSArray, Options)
  // we expect that a number will be passed as 3rd argument
  // (SimplifiedLowering takes the type from the first overloaded function).
  assertUnoptimized(overloaded_test);
  assertEquals(0, fast_c_api.fast_call_count());
})();

//----------- Test different TypedArray functions. -----------
// ----------- add_all_<TYPE>_typed_array -----------
// `add_all_<TYPE>_typed_array` have the following signature:
// double add_all_<TYPE>_typed_array(bool /*should_fallback*/, FastApiTypedArray<TYPE>)

(function () {
  function int32_test(should_fallback = false) {
    let typed_array = new Int32Array([-42, 1, 2, 3]);
    return fast_c_api.add_all_int32_typed_array(false /* should_fallback */,
      typed_array);
  }

  %PrepareFunctionForOptimization(int32_test);
  let result = int32_test();
  assertEquals(-36, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(int32_test);
  result = int32_test();
  assertEquals(-36, result);
  assertOptimized(int32_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();

(function () {
  function uint32_test(should_fallback = false) {
    let typed_array = new Uint32Array([1, 2, 3]);
    return fast_c_api.add_all_uint32_typed_array(false /* should_fallback */,
      typed_array);
  }

  %PrepareFunctionForOptimization(uint32_test);
  let result = uint32_test();
  assertEquals(6, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(uint32_test);
  result = uint32_test();
  assertEquals(6, result);
  assertOptimized(uint32_test);
  assertEquals(1, fast_c_api.fast_call_count());
})();

(function () {
  function detached_typed_array_test(should_fallback = false) {
    let typed_array = new Int32Array([-42, 1, 2, 3]);
    %ArrayBufferDetach(typed_array.buffer);
    return fast_c_api.add_all_int32_typed_array(false /* should_fallback */,
      typed_array);
  }

  %PrepareFunctionForOptimization(detached_typed_array_test);
  let result = detached_typed_array_test();
  assertEquals(0, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(detached_typed_array_test);
  result = detached_typed_array_test();
  assertEquals(0, result);
  assertOptimized(detached_typed_array_test);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());
})();

(function () {
  function shared_array_buffer_ta_test(should_fallback = false) {
    let sab = new SharedArrayBuffer(16);
    let typed_array = new Int32Array(sab);
    typed_array.set([-42, 1, 2, 3]);
    return fast_c_api.add_all_int32_typed_array(false /* should_fallback */,
      typed_array);
  }

  %PrepareFunctionForOptimization(shared_array_buffer_ta_test);
  let result = shared_array_buffer_ta_test();
  assertEquals(-36, result);

  fast_c_api.reset_counts();
  %OptimizeFunctionOnNextCall(shared_array_buffer_ta_test);
  result = shared_array_buffer_ta_test();
  assertEquals(-36, result);
  assertOptimized(shared_array_buffer_ta_test);
  assertEquals(0, fast_c_api.fast_call_count());
  assertEquals(1, fast_c_api.slow_call_count());
})();
