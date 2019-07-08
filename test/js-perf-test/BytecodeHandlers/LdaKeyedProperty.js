// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function addBenchmark(name, test) {
  new BenchmarkSuite(name, [1000],
      [
        new Benchmark(name, false, false, 0, test)
      ]);
}

function objectLookupStringConstant() {
  const x = { 1: "foo" };
  const arr = [];

  for (var i = 0; i < 1000; ++i) {
    arr.push(x["1"]);
  }

  return arr;
}

function objectLookupIndexNumber() {
  const x = { 1: "foo" };
  const arr = [];
  const a = 1;

  for (var i = 0; i < 1000; ++i) {
    const p = x[a];
    arr.push(p);
  }

  return arr;
}

function objectLookupIndexString() {
  const x = { 1: "foo" };
  const arr = [];
  const a = "1";

  for (var i = 0; i < 1000; ++i) {
    const p = x[a];
    arr.push(p);
  }

  return arr;
}

addBenchmark('Object-Lookup-String-Constant', objectLookupStringConstant);
addBenchmark('Object-Lookup-Index-Number', objectLookupIndexNumber);
addBenchmark('Object-Lookup-Index-String', objectLookupIndexString);
