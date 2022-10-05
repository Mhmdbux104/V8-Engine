// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

d8.file.execute('bigint-util.js');

let random_dividends = [];
let random_divisors = [];

// This dummy ensures that the feedback for benchmark.run() in the Measure
// function from base.js is not monomorphic, thereby preventing the benchmarks
// below from being inlined. This ensures consistent behavior and comparable
// results.
new BenchmarkSuite('Prevent-Inline-Dummy', [10000], [
  new Benchmark('Prevent-Inline-Dummy', true, false, 0, () => {})
]);


new BenchmarkSuite(`Divide-Small`, [1000], [
  new Benchmark(`Divide-Small`, true, false, 0, TestDivide,
    () => SetUpRandomBigInts(60, 32))
]);


new BenchmarkSuite(`Divide-Large`, [100000], [
  new Benchmark(`Divide-Large`, true, false, 0, TestDivide,
    () => SetUpRandomBigInts(8192, 4096))
]);


new BenchmarkSuite(`Divide-LargerThanSmall`, [1000], [
  new Benchmark(`Divide-LargerThanSmall`, true, false, 0, TestDivide,
    () => SetUpRandomBigInts(68, 32))
]);


new BenchmarkSuite(`Divide-Random`, [10000], [
  new Benchmark(`Divide-Random`, true, false, 0, TestDivide,
    SetUpTestDivideRandom)
]);


function SetUpRandomBigInts(bits_dividend, bits_divisor) {
  // RandomBigIntWithBits needs multiples of 4 bits.
  bits_dividend = Math.floor(bits_dividend / 4) * 4;
  bits_divisor = Math.floor(bits_divisor / 4) * 4;

  random_dividends = [];
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    const bigint = RandomBigIntWithBits(bits_dividend);
    random_dividends.push(Math.random() < 0.5 ? -bigint : bigint);
  }

  random_divisors = [];
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    const bigint = RandomBigIntWithBits(bits_divisor);
    random_divisors.push(Math.random() < 0.5 ? -bigint : bigint);
  }
}


function SetUpTestDivideRandom() {
  random_dividends = [];
  // RandomBigIntWithBits needs multiples of 4 bits.
  const max_in_4bits = RANDOM_BIGINTS_MAX_BITS / 4;
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    const bits = Math.floor(Math.random() * max_in_4bits) * 4;
    const bigint = RandomBigIntWithBits(bits);
    random_dividends.push(Math.random() < 0.5 ? -bigint : bigint);
  }

  random_divisors = [];
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    // Avoid divide-by-zero
    const bits = Math.floor(1 + Math.random() * (max_in_4bits - 1)) * 4;
    const bigint = RandomBigIntWithBits(bits);
    random_divisors.push(Math.random() < 0.5 ? -bigint : bigint);
  }
}


function TestDivide() {
  let sum = 0n;

  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    sum += random_dividends[i] / random_divisors[i + 1];
  }

  return sum;
}
