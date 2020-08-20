// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const DETERMINISTIC_RUNS = 100000;
new BenchmarkSuite('Monomorphic', [1000], [
  new Benchmark('Monomorphic', false, false, DETERMINISTIC_RUNS, runBenchmark)
]);

class A { };
A.prototype.super_prop = 10;

class B extends A {
  test() {
    return super.super_prop;
  }
};

const o = new B();

function runBenchmark() {
  o.test();
}
