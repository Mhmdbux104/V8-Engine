// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This benchmark is based on
// https://bugs.chromium.org/p/v8/issues/detail?id=11614

new BenchmarkSuite('ES5', [1000], [
  new Benchmark('ES5', false, false, 0, ES5),
]);

function ES5() {
  "use strict";
  let props = { key: "abc", ref: 1234, a: 10, b: 20, c: 30, d: 40, e: 50 };
  let key, ref, normalizedProps = {};
  for (let i in props) {
    if (i == 'key') key = props[i];
    else if (i == 'ref') ref = props[i];
    else normalizedProps[i] = props[i];
  }
}
