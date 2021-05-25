// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls --allow-natives-syntax --opt
// Flags: --no-always-opt
// Flags: --deopt-every-n-times=0

const fast_c_api = new d8.test.FastCAPI();
// We create another API object to avoid migrating the map of fast_c_api
// when using it as a prototype.
const another_fast_c_api = new d8.test.FastCAPI();

function is_fast_c_api_object(obj, should_fallback = false) {
  return fast_c_api.is_fast_c_api_object(should_fallback, obj);
}

%PrepareFunctionForOptimization(is_fast_c_api_object);
is_fast_c_api_object(another_fast_c_api);
%OptimizeFunctionOnNextCall(is_fast_c_api_object);
is_fast_c_api_object(another_fast_c_api);

const start = performance.now();

const iterations = 10000000;
for (let i = 0; i < iterations; i++) {
  is_fast_c_api_object(another_fast_c_api);
}

print(performance.now() - start);
