// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

load('bigint-util.js');


const csv_format = true;
const TEST_ITERATIONS = 10000;
const DIGITS_RANGE_BEGIN = 0;
const DIGITS_RANGE_END = 100;
const DIGITS_RANGE_STEP = 1;
const RNG_SEED = 137523;
let results = [];

function ForEachDigits(fun) {
  for(let digits = DIGITS_RANGE_BEGIN; digits <= DIGITS_RANGE_END; digits += DIGITS_RANGE_STEP) {
    fun(digits);
  }
}

function Warmup1(fun) {
  ForEachDigits((digits) => {
    fun(RandomBigIntWithDigits(digits, true));
    fun(RandomBigIntWithDigits(digits, false));
  });
}

function Warmup2(fun) {
  ForEachDigits((digits) => {
    fun(RandomBigIntWithDigits(digits, true), RandomBigIntWithDigits(digits, false));
    fun(RandomBigIntWithDigits(digits, false), RandomBigIntWithDigits(digits, true));
  });
}

class Result {
  constructor(benchmarkDurationMS, benchmarkIterations) {
    this.benchmarkDurationMS_ = benchmarkDurationMS;
    this.benchmarkIterations_ = benchmarkIterations;
  }

  BenchmarkDurationMS() { return this.benchmarkDurationMS_; }
  BenchmarkIterations() { return this.benchmarkIterations_; }
  IterationDurationNS() { return this.benchmarkDurationMS_ / (this.benchmarkIterations_ / 1000000); }
}

function LogReadable() {
  for(let b in results) {
    for(let i in results[b]) {
      const r = results[b][i];
      if(r) {
        console.log(
          `${b}[${i.toString().padStart(3, '0')}]: ` +
          `${r.BenchmarkDurationMS().toFixed(2).toString().padStart(4, '0')} ms ` +
          `| ${r.IterationDurationNS().toFixed(2).toString().padStart(4, '0')} ns/iteration`);
      }
    }
  }
}

function LogCsv() {
  let s = "Case";
  ForEachDigits((digits) => s += "," + digits);
 console.log(s);
  for(let k in results) {
    s = k;
    ForEachDigits((digits) => {
      s += ",";
      if(results[k][digits]) {
        s += results[k][digits].IterationDurationNS();
      }
    });
    console.log(s);
  }
}

function AddResult(benchmarkName, digits, benchmarkDurationMS) {
  if(!results[benchmarkName]) {
    results[benchmarkName] = [];
  }
  results[benchmarkName][digits] = new Result(benchmarkDurationMS, TEST_ITERATIONS);
}


// ================ UUT ===================
function TestAddWithTypeError(initial) {
  let sum = initial;
  for (let i = 0; i < TEST_ITERATIONS; ++i) {
    try {
      sum = 0 + sum;
    }
    catch(e) {
    }
  }
  return sum;
}

function TestAddToSum(initial, add) {
  let sum = initial;
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    sum = add + sum;
  }
  return sum;
}

function TestAdd(a, b) {
  let sum = a;
  for(let i = 0; i < TEST_ITERATIONS; ++i) {
    sum = a + b;
  }
  return sum;
}

// ============== TEST CASES ==============
function CaseAddZeroPos() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAdd(0n, input);
    const end = performance.now();

    AddResult("AddZeroPos", digits, end - start);
  });
}

function CaseAddZeroNeg() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, true, rng);

    const start = performance.now();
    TestAdd(0n, input);
    const end = performance.now();

    AddResult("AddZeroNeg", digits, end - start);
  });
}


function CaseAddWithTypeError() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddWithTypeError(input);
    const end = performance.now();

    AddResult("AddWithTypeError", digits, end - start);
  });
}


function CaseAddWithSameSign() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = SmallRandomBigIntWithDigits(digits, false, rng);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddToSum(initial, input);
    const end = performance.now();

    AddResult("AddWithSameSign", digits, end - start);
  });
}


function CaseAddWithDifferentSign() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = MaxBigIntWithDigits(digits, true, rng);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddToSum(initial, input);
    const end = performance.now();

    AddResult("AddWithDifferentSign", digits, end - start);
  });
}


function CaseAddWithGrow() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const base = MaxBigIntWithDigits(digits, false);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAdd(base, input);
    const end = performance.now();

    AddResult("AddWithGrow", digits, end - start);
  });
}

function CaseAddWithShrink() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = SmallRandomBigIntWithDigits(digits + 1, true, rng);
    const input = MaxBigIntWithDigits(digits, false);

    const start = performance.now();
    TestAdd(initial, input);
    const end = performance.now();

    AddResult("AddWithShrink", digits, end - start);
  });
}

function CaseAddWithPredictableCarry() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const a = SmallRandomBigIntWithDigits(digits, false, rng);
    const b = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAdd(a, b);
    const end = performance.now();

    AddResult("AddWithPredictableCarry", digits, end - start);
  });
}

function CaseAddWithUnpredictableCarry() {
  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = SmallRandomBigIntWithDigits(digits, false, rng);
    const b = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddToSum(initial, b);
    const end = performance.now();

    AddResult("AddWithUnpredictableCarry", digits, end - start);
  });
}

// ============== RUN TESTS =============
// warm up and optimization
Warmup1(TestAddWithTypeError);
Warmup2(TestAdd);
Warmup2(TestAddToSum);
%OptimizeFunctionOnNextCall(TestAddWithTypeError);
%OptimizeFunctionOnNextCall(TestAdd);
%OptimizeFunctionOnNextCall(TestAddToSum);
Warmup1(TestAddWithTypeError);
Warmup2(TestAdd);
Warmup2(TestAddToSum);

// actual tests
CaseAddZeroPos();
CaseAddZeroNeg();
CaseAddWithTypeError();
CaseAddWithSameSign();
CaseAddWithDifferentSign();
CaseAddWithGrow();
CaseAddWithShrink();
CaseAddWithPredictableCarry();
CaseAddWithUnpredictableCarry();

// print results
if(csv_format) {
  LogCsv();
} else {
  LogReadable();
}
