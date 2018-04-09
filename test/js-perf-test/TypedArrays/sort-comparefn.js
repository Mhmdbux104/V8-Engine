// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(() => {

var typedArrayIntConstructors = [
  Uint8Array, "Uint8",
  Int8Array, "Int8",
  Uint16Array, "Uint16",
  Int16Array, "Int16",
  Uint32Array, "Uint32",
  Int32Array, "Int32",
  Uint8ClampedArray, "Uint8ClampedArray",
];

var typedArrayFloatConstructors = [
  Float32Array, "Float32",
  Float64Array, "Float64",
];

function cmp_smaller(a, b) {
  if (a < b) return -1;
  if (b < a) return 1;
  return 0;
}

function cmp_greater(a, b) { cmp_smaller(b, a); }

function createBenchmarks(constructors) {
  var benchmarks = [];
  for (var i = 0; i < constructors.length; i += 2) {
    benchmarks.push(new TypedArraySortBench(constructors[i + 1],
                    constructors[i], [cmp_smaller, cmp_greater]));
  }
  return benchmarks;
}

var size = 3000;
var initialLargeFloat64Array = new Array(size);
for (var i = 0; i < size; ++i) {
  initialLargeFloat64Array[i] = Math.random();
}
initialLargeFloat64Array = new Float64Array(initialLargeFloat64Array);

function TypedArraySortBench(name, constructor, comparefns) {
  Benchmark.call(this, 'Sort' + name, false, false, 0,
                 () => this.sorting(),
                 () => this.setup(),
                 () => this.tearDown());
  this.constructor = constructor;
  this.comparefns = comparefns;
}

TypedArraySortBench.prototype = Object.create(Benchmark.prototype);
TypedArraySortBench.prototype.sorting = function() {
  for (cmpfn of this.comparefns) {
    this.largeArray.sort(cmpfn);
  }
}

TypedArraySortBench.prototype.setup = function() {
  this.largeArray = new this.constructor(initialLargeFloat64Array);
}

TypedArraySortBench.prototype.tearDown = function() {
  // We can only check that the last compare fn holds
  var cmpfn = this.comparefns[this.comparefns.length - 1];
  for (var i = 0; i < size - 1; ++i) {
    if (cmpfn(this.largeArray[i], this.largeArray[i + 1]) > 0) {
      throw new TypeError("Unexpected result!\n" + this.largeArray);
    }
  }
  this.largeArray = void 0;
}

new BenchmarkSuite('SortCustomCompareFnIntTypes', [1000],
                   createBenchmarks(typedArrayIntConstructors));
new BenchmarkSuite('SortCustomCompareFnFloatTypes', [1000],
                   createBenchmarks(typedArrayFloatConstructors));

})();
