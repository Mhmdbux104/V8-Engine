// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises basic fast call functionality and is mostly
// there to allow fuzzing of this functionality.

// Flags: --turbo-fast-api-calls --allow-natives-syntax
// --stress-opt is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-stress-opt --opt
const fast_c_api = d8.test.fast_c_api.create();

const max_safe_float = 16777215;  //2^24-1
function foo(should_fallback = false) {
  return fast_c_api.add_all(
    -42, 42, Number.MIN_SAFE_INTEGER, Number.MAX_SAFE_INTEGER, max_safe_float * 0.5, Math.PI, should_fallback);
}

%PrepareFunctionForOptimization(foo);
const res = foo();
%OptimizeFunctionOnNextCall(foo);

// Test that regular call hits the fast path.
fast_c_api.reset_counts();
assertEquals(res, foo());
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(0, fast_c_api.slow_call_count());

// Test fallback to slow path.
fast_c_api.reset_counts();
assertEquals(res, foo(true));
assertEquals(0, fast_c_api.fast_call_count());
assertEquals(1, fast_c_api.slow_call_count());

// Test that no fallback hits the fast path again.
fast_c_api.reset_counts();
assertEquals(res, foo());
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(0, fast_c_api.slow_call_count());
