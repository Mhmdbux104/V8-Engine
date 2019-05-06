// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

const ITERATIONS = 100;

new BenchmarkSuite('BigInt-ToBoolean', [1000], [
  new Benchmark('BigInt-ToBoolean', true, false, 0, TestToBoolean),
]);

// Using variables (constants) is required to prevent optimization.
const bigint1 = 42n;
const bigint2 = 32n;
let kl = true;

function TestToBoolean() {
    for (let i = 0; i < ITERATIONS; ++i) {
        // Store to a global to prevent elimination.
        // Keep a depedency on the loop counter to prevent hoisting.
        kl = Boolean(i % 2 ? bigint1 : bigint2);
    }
}
