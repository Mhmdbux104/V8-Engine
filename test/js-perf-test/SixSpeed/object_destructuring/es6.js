// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This benchmark is based on
// https://bugs.chromium.org/p/v8/issues/detail?id=11614

new BenchmarkSuite('ES6', [1000], [
  new Benchmark('ES6', false, false, 0, ES6),
]);

function ES6() {
  "use strict";
  let props = { key: "abc", ref: 1234, a: 10, b: 20, c: 30, d: 40, e: 50 };
  let { key, ref, ...normalizedProps } = props;
}
