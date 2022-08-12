// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

d8.file.execute('bigint-util.js');

let random_exponents = [];

// This dummy ensures that the feedback for benchmark.run() in the Measure
// function from base.js is not monomorphic, thereby preventing the benchmarks
// below from being inlined. This ensures consistent behavior and comparable
// results.
new BenchmarkSuite('Prevent-Inline-Dummy', [10000], [
  new Benchmark('Prevent-Inline-Dummy', true, false, 0, () => {})
]);


new BenchmarkSuite('Exponentiate-Exponent-Zero', [1000], [
  new Benchmark('Exponentiate-Exponent-Zero', true, false, 0, TestExponentiateExponentZero)
]);


new BenchmarkSuite('Exponentiate-Base-Zero', [1000], [
  new Benchmark('Exponentiate-Base-Zero', true, false, 0, () => TestExponentiateBase(0n),
    SetUpRandomExponents)
]);


new BenchmarkSuite('Exponentiate-Base-Neg-One', [1000], [
  new Benchmark('Exponentiate-Base-Neg-One', true, false, 0, () => TestExponentiateBase(-1n),
    SetUpRandomExponents)
]);


new BenchmarkSuite('Exponentiate-Base-Two', [1000], [
  new Benchmark('Exponentiate-Base-Two', true, false, 0, () => TestExponentiateBase(2n),
    SetUpRandomExponents)
]);


function TestExponentiateExponentZero() {
  let sum = 0n;

  for (let i = 0n; i < TEST_ITERATIONS; ++i) {
    sum += i ** 0n;
  }

  return sum;
}


function SetUpRandomExponents() {
  random_exponents = [];
  // Restrict the maximum length of exponents to 16 bits.
  const max_in_4bits = 4;
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    const bits = Math.floor(Math.random() * max_in_4bits) * 4;
    const bigint = RandomBigIntWithBits(bits);
    // Exponents are non-negative.
    random_exponents.push(bigint);
  }
}


function TestExponentiateBase(base) {
  let sum = 0n;

  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    sum += base ** random_exponents[i];
  }

  return sum;
}
