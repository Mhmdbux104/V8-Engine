// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const fast_c_api = new d8.test.FastCAPI();
const iterations = 10_000_000;

function measure(label, target) {
  console.log("Start measuring", label);
  let start = performance.now();
  target();
  let end = performance.now();
  console.log(label, (end - start));
}

(function measureAddAllNoOptions() {
  measure("add_all (NO option):", () => {
    for (let i = 0; i < iterations; ++i) {
      fast_c_api.add_all_no_options(false, 1, 2, 3, 4, 5, 6);
    }
  });
})();

(function measureAddAll() {
  measure("add_all (with options):", () => {
    for (let i = 0; i < iterations; ++i) {
      fast_c_api.add_all(false, 1, 2, 3, 4, 5, 6);
    }
  });
})();

(function noopMaybeFast() {
  measure("noop_maybe_fast:", () => {
    for (let i = 0; i < iterations; ++i) {
      fast_c_api.noop_maybe_fast();
    }
  });
})();

(function noopAlwaysSlow() {
  measure("noop_always_slow:", () => {
    for (let i = 0; i < iterations; ++i) {
      fast_c_api.noop_always_slow();
    }
  });
})();
