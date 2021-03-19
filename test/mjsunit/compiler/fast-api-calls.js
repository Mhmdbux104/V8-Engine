// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises basic fast call functionality and is mostly
// there to allow fuzzing of this functionality.

// Flags: --turbo-fast-api-calls --allow-natives-syntax
// --stress-opt is disabled because we rely on particular feedback for
// optimizing to the fastest path.
// Flags: --no-stress-opt
const fast_c_api = d8.test.fast_c_api.create();
fast_c_api.reset_counts();

function foo() {
  return fast_c_api.add_primitive(2,3);
}

%PrepareFunctionForOptimization(foo);
const res = foo();
%OptimizeFunctionOnNextCall(foo);
assertEquals(res, foo());
assertEquals(1, fast_c_api.fast_call_count());
assertEquals(1, fast_c_api.slow_call_count());
