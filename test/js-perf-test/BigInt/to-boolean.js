// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

const ITERATIONS = 10000000;

new BenchmarkSuite('ToBoolean', [100000], [
    new Benchmark('ToBoolean', true, false, 0, TestToBoolean),
]);

let bigint = 42n;
let bigint2 = 32n;

let kl = true;

function TestToBoolean() {
    for(let i = 0; i < ITERATIONS; ++i) {
        // store to a global to prevent elimination
        // keep a depedency on the loop counter to prevent hoisting
        kl = (Boolean(i % 2 ? bigint : bigint2));
    }
}
