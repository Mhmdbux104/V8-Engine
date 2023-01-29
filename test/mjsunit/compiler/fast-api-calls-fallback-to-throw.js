// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises fast API calls triggering a fallback and throwing from
// the slow callback.

// Flags: --turbo-fast-api-calls --expose-fast-api --allow-natives-syntax --turbofan
// --always-turbofan is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-always-turbofan
// The test relies on optimizing/deoptimizing at predictable moments, so
// it's not suitable for deoptimization fuzzing.
// Flags: --deopt-every-n-times=0

assertThrows(() => d8.test.FastCAPI());
const fast_c_api = new d8.test.FastCAPI();

function fallback_to_throw(should_fallback = false) {
  return fast_c_api.fallback_to_throw(should_fallback);
}

%PrepareFunctionForOptimization(fallback_to_throw);
fallback_to_throw();
assertEquals(0, fast_c_api.fast_call_count());
assertEquals(1, fast_c_api.slow_call_count());

%OptimizeFunctionOnNextCall(fallback_to_throw);
try {
  fallback_to_throw(true);
  throw new Error("No throw happened");
} catch (err) {
  if (!(err instanceof Error) || err.message !== "Throw requested") {
    throw err;
  }
}
// assertEquals(1, fast_c_api.fast_call_count());
// assertEquals(2, fast_c_api.slow_call_count());

while (true) {
  try {
    fast_c_api.fallback_to_throw(true);
  } catch {}
}
