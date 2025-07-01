// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

new BenchmarkSuite('ForOf', [3000], [
  new Benchmark(
      'ArrayValues', false, false, 0, ForOf, ForOfArraySetup, ForOfTearDown),
]);

var iterable;
var N = 100;
var expected, result;

function ForOfArraySetupHelper(constructor) {
  iterable = new constructor(N);
  for (var i = 0; i < N; i++) iterable[i] = i;
  expected = N - 1;
}

function ForOfArraySetup() {
  ForOfArraySetupHelper(Array);
  // Default iterator is values().
}

function Equals(expected, actual) {
  if (expected === actual) return true;
  if (typeof expected !== typeof actual) return false;
  if (typeof expected !== 'object') return false;
  for (var k of Object.keys(expected)) {
    if (!(k in actual)) return false;
    if (!Equals(expected[k], actual[k])) return false;
  }
  for (var k of Object.keys(actual)) {
    if (!(k in expected)) return false;
  }
  return true;
}

function ForOfTearDown() {
  iterable = null;
  if (!Equals(expected, result)) {
    throw new Error('Bad result: ' + result);
  }
}

function ForOf() {
  for (var x of iterable) {
    result = x;
  }
}
