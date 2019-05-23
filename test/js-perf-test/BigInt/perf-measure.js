// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

load('bigint-util.js');


const csv_format = true;
const LOOP_ITERATIONS = 10000;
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
  results[benchmarkName][digits] = new Result(benchmarkDurationMS, LOOP_ITERATIONS);
}


// ================ UUT ===================
function TestAddZeroN(x) {
  let sum = x;
  for (let i = 0; i < LOOP_ITERATIONS; ++i) {
    sum = 0n + sum;
  }
  return sum;
}

function TestAddWithTypeErrorN(input) {
  let sum = input;
  for (let i = 0; i < LOOP_ITERATIONS; ++i) {
    try {
      sum = 0 + sum;
    }
    catch(e) {
    }
  }
  return sum;
}

function TestAddN(initial, add) {
  let sum = initial;
  for(let i = 0; i < LOOP_ITERATIONS; ++i) {
    sum = add + sum;
  }
  return sum;
}

function TestAddToN(base, add) {
  let sum = base;
  for(let i = 0; i < LOOP_ITERATIONS; ++i) {
    sum = base + add;
  }
  return sum;
}

// ============== TEST CASES ==============
function CaseAddZeroPos() {
  Warmup1(TestAddZeroN);
  %OptimizeFunctionOnNextCall(TestAddZeroN);
  Warmup1(TestAddZeroN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddZeroN(input);
    const end = performance.now();

    AddResult("AddZeroPos", digits, end - start);
  });
}

function CaseAddZeroNeg() {
  Warmup1(TestAddZeroN);
  %OptimizeFunctionOnNextCall(TestAddZeroN);
  Warmup1(TestAddZeroN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, true, rng);

    const start = performance.now();
    TestAddZeroN(input);
    const end = performance.now();

    AddResult("AddZeroNeg", digits, end - start);
  });
}


function CaseAddWithTypeError() {
  Warmup1(TestAddWithTypeErrorN);
  %OptimizeFunctionOnNextCall(TestAddWithTypeErrorN);
  Warmup1(TestAddWithTypeErrorN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const input = RandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddWithTypeErrorN(input);
    const end = performance.now();

    AddResult("AddWithTypeError", digits, end - start);
  });
}


function CaseAddWithSameSign() {
  Warmup2(TestAddN);
  %OptimizeFunctionOnNextCall(TestAddN);
  Warmup2(TestAddN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = SmallRandomBigIntWithDigits(digits, false, rng);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddN(initial, input);
    const end = performance.now();

    AddResult("AddWithSameSign", digits, end - start);
  });
}


function CaseAddWithDifferentSign() {
  Warmup2(TestAddN);
  %OptimizeFunctionOnNextCall(TestAddN);
  Warmup2(TestAddN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = MaxBigIntWithDigits(digits, true, rng);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddN(initial, input);
    const end = performance.now();

    AddResult("AddWithDifferentSign", digits, end - start);
  });
}


function CaseAddWithGrow() {
  Warmup2(TestAddToN);
  %OptimizeFunctionOnNextCall(TestAddToN);
  Warmup2(TestAddToN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const base = MaxBigIntWithDigits(digits, false);
    const input = SmallRandomBigIntWithDigits(digits, false, rng);

    const start = performance.now();
    TestAddToN(base, input);
    const end = performance.now();

    AddResult("AddWithGrow", digits, end - start);
  });
}

function CaseAddWithShrink() {
  Warmup2(TestAddToN);
  %OptimizeFunctionOnNextCall(TestAddToN);
  Warmup2(TestAddToN);

  const rng = new Rng(RNG_SEED);

  ForEachDigits((digits) => {
    const initial = SmallRandomBigIntWithDigits(digits + 1, true, rng);
    const input = MaxBigIntWithDigits(digits, false);

    const start = performance.now();
    TestAddToN(initial, input);
    const end = performance.now();

    AddResult("AddWithShrink", digits, end - start);
  });
}




// ============== RUN TESTS =============
CaseAddZeroPos();
CaseAddZeroNeg();
CaseAddWithTypeError();
CaseAddWithSameSign();
CaseAddWithDifferentSign();
CaseAddWithGrow();
CaseAddWithShrink();


if(csv_format) {
  LogCsv();
} else {
  LogReadable();
}
