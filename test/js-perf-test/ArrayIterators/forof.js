// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

new BenchmarkSuite('ForOf', [1000], [
  new Benchmark(
      'ArrayValues', false, false, 0, ForOf, ForOfArraySetup, ForOfTearDown),
]);

var iterable;
var N = 100;
var expected, result;

function ForOfArraySetupHelper(constructor) {
  iterable = new constructor(N);
  for (var i = 0; i < N; i++) iterable[i] = i + 1;
  expected = N - 1;
}

function ForOfArraySetup() {
  ForOfArraySetupHelper(Array);
  // Default iterator is values().
}

function ForOfTearDown() {
  iterable = null;
  if (!Equals(expected, result)) {
    throw new Error('Bad result: ' + result);
  }
}

function ForOf() {
  for (var x of iterable) {
    result = x - 1;
  }
}
