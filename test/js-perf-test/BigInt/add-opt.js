// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

d8.file.execute('bigint-util.js');

let random_bigints = [];

// This dummy ensures that the feedback for benchmark.run() in the Measure
// function from base.js is not monomorphic, thereby preventing the benchmarks
// below from being inlined. This ensures consistent behavior and comparable
// results.
new BenchmarkSuite('Prevent-Inline-Dummy', [10000], [
  new Benchmark('Prevent-Inline-Dummy', true, false, 0, () => {})
]);


new BenchmarkSuite('Add-Small', [1000], [
  new Benchmark('Add-Small', true, false, 0, TestAddSmall, SetUpTestAddSmall)
]);


function Add(a, b) {
  return a + b;
}


function SetUpTestAddSmall() {
  random_bigints = [];
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    const bigint = RandomBigIntWithBits(32);
    random_bigints.push(Math.random() < 0.5 ? -bigint : bigint);
  }

  %PrepareFunctionForOptimization(Add);
  Add(1n, 2n);
  Add(3n, 4n);
  %OptimizeFunctionOnNextCall(Add);
  Add(5n, 6n);
}


function TestAddSmall() {
  let sum = 0n;

  for (let i = 0; i < TEST_ITERATIONS - 1; ++i) {
    sum += Add(random_bigints[i], random_bigints[i + 1]);
  }

  return sum;
}
