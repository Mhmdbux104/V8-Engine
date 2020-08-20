// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const DETERMINISTIC_RUNS = 100000;
new BenchmarkSuite('Polymorphic-Mixin', [1000], [
  new Benchmark('Polymorphic-Mixin', false, false, DETERMINISTIC_RUNS,
                runBenchmark)
]);

function createSuperclass() {
  class A { };
  A.prototype.super_prop = 10;
  return A;
}

function createSubclass() {
  const superClass = createSuperclass();
  class B extends superClass {
    test() {
      return super.super_prop;
    }
  };
  return B;
}

const b1 = createSubclass();
const b2 = createSubclass();

const objects = [
  new b1(),
  new b2()
];

let ix = 0;

function runBenchmark() {
  objects[ix % objects.length].test();
  ++ix;
}
