// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const TEST_ITERATIONS = 100000;

// This dummy ensures that the feedback for benchmark.run() in the Measure
// function from base.js is not monomorphic, thereby preventing the benchmarks
// below from being inlined. This ensures consistent behavior and comparable
// results.
new BenchmarkSuite('Prevent-Inline-Dummy', [100000], [
  new Benchmark('Prevent-Inline-Dummy', true, false, 0, () => {})
]);

new BenchmarkSuite('Equal-SmiNumber', [100000], [
  new Benchmark('Equal-SmiNumber', true, false, 0, TestEqualSmiNumber,
    SetUpEqualSmiNumber)
]);

new BenchmarkSuite('Equal-SmiOddball', [100000], [
  new Benchmark('Equal-SmiOddball', true, false, 0, TestEqualSmiOddball,
    SetUpEqualSmiOddball)
]);

new BenchmarkSuite('Equal-NumberOddball', [100000], [
  new Benchmark('Equal-NumberOddball', true, false, 0, TestEqualNumberOddball,
    SetUpEqualNumberOddball)
]);

new BenchmarkSuite('Equal-OddballOddball', [100000], [
  new Benchmark('Equal-OddballOddball', true, false, 0, TestEqualOddballOddball,
    SetUpEqualOddballOddball)
]);


let a_smi_number = [];
function SetUpEqualSmiNumber() {
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    a_smi_number[i] = 38.13;
  }
}

function TestEqualSmiNumber() {
  let result = false;
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    result = result || (11 == a_smi_number[i]);
  }
  return result;
}


let a_smi_oddball = [];
function SetUpEqualSmiOddball() {
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    a_smi_oddball[i] = ((i * i) % 217 + 3) | 0;
  }
}

function TestEqualSmiOddball() {
  let result = false;
  for(let i = 1; i < TEST_ITERATIONS; ++i) {
    result = result || (a_smi_oddball[i] == false);
  }
  return result;
}


let a_number_oddball = [];
function SetUpEqualNumberOddball() {
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    a_number_oddball[i] = (i + 12.3) * 1.8;
  }
}

function TestEqualNumberOddball() {
  let result = false;
  for(let i = 1; i < TEST_ITERATIONS; ++i) {
    result = result || (a_number_oddball[i] == false);
  }
  return result;
}


let a_oddball_oddball = [];
function SetUpEqualOddballOddball() {
  for(let i = 0; i < TEST_ITERATIONS + 1; ++i) {
    a_oddball_oddball[i] = (i % 2 == 0);
  }
}

function TestEqualOddballOddball() {
  let result = false;
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    result = result || (a_oddball_oddball[i] == a_oddball_oddball[i+1]);
  }
  return result;
}
