// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const DETERMINISTIC_RUNS = 100000;
new BenchmarkSuite('Megamorphic-Mixin', [1000], [
  new Benchmark('Megamorphic-Mixin', false, false, DETERMINISTIC_RUNS,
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

const NO_CLASSES = 10;
let objects = [];
for (let i = 0; i < NO_CLASSES; ++i) {
  const klass = createSubclass();
  objects.push(new klass());
}

let ix = 0;

function runBenchmark() {
  objects[ix % objects.length].test();
  ++ix;
}
