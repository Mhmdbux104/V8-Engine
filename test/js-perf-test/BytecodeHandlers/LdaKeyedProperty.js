// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function addBenchmark(name, test) {
  new BenchmarkSuite(name, [1000],
      [
        new Benchmark(name, false, false, 0, test)
      ]);
}

function lookupStringConstant(x) {
  const p = x["1"];
  return p;
}

function lookupIndexNumber(x) {
  const a = 1;
  const p = x[a];
  return p;
}

function lookupIndexString(x) {
  const a = "1";
  const p = x[a];
  return p;
}

function objectLookupStringConstant() {
  const x = { 1: "foo" };
  const arr = [];

  for (var i = 0; i < 1000; ++i) {
    arr.push(lookupStringConstant(x));
  }

  return arr;
}

function objectLookupIndexNumber() {
  const x = { 1: "foo" };
  const arr = [];

  for (var i = 0; i < 1000; ++i) {
    arr.push(lookupIndexNumber(x));
  }

  return arr;
}

function objectLookupIndexString() {
  const x = { 1: "foo" };
  const arr = [];

  for (var i = 0; i < 1000; ++i) {
    arr.push(lookupIndexString(x));
  }

  return arr;
}

addBenchmark('Object-Lookup-String-Constant', objectLookupStringConstant);
addBenchmark('Object-Lookup-Index-Number', objectLookupIndexNumber);
addBenchmark('Object-Lookup-Index-String', objectLookupIndexString);
