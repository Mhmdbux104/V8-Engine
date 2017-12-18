// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

new BenchmarkSuite('StringIndexOfConstant', [1000], [
  new Benchmark('StringIndexOfToplevel', false, false, 0,
  StringIndexOfWithTypes, StringIndexOfWithTypesSetup, StringIndexOfWithTypesTearDown),
]);

new BenchmarkSuite('StringIndexOfNonConstant', [1000], [
  new Benchmark('StringIndexOfFunction', false, false, 0,
  StringIndexOf, StringIndexOfSetup, StringIndexOfTearDown),
]);

var subject;
var search;
var sum;

function StringIndexOfWithTypesSetup() {
  subject = "aaaaaaaaaaaaaaaaaaaab";
  search = "a";
  sum = 0;
}

function StringIndexOfWithTypes() {
  var iters = 10 ** 6;

  for (var i = 0; i < iters; i++) {
  sum += subject.indexOf(search);
  }
}

function StringIndexOfWithTypesTearDown() {
  return sum === 0;
}

var subject_types = 1;
var search_types = 1;
var sum_types;

function StringIndexOfSetup() {
  subject_types = "aaaaaaaaaaaaaaaaaaaab";
  search_types = "a";
  sum_types = 0;
}

function StringIndexOf() {
  var iters = 10 ** 6;

  for (var i = 0; i < iters; i++) {
  sum_types += subject_types.indexOf(search_types);
  }
}

function StringIndexOfTearDown() {
  return sum_types === 0;
}
