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

function createBenchmarks(constructors) {
  var benchmarks = [];
  for (var i = 0; i < constructors.length; i += 2) {
    benchmarks.push(new TypedArraySortBench(constructors[i + 1],
                    constructors[i]));
  }
  return benchmarks;
}

var size = 3000;
var initialLargeArray = new Array(size);
for (var i = 0; i < size; ++i) {
  initialLargeArray[i] = Math.random() * 3000;
}
const initialLargeFloat64Array = new Float64Array(initialLargeArray);

function TypedArraySortBench(name, constructor) {
  Benchmark.call(this, 'Sort' + name, false, false, 0,
                 () => this.sorting(),
                 () => this.setup(),
                 () => this.tearDown());
  this.constructor = constructor;
}

TypedArraySortBench.prototype = Object.create(Benchmark.prototype);
TypedArraySortBench.prototype.sorting = function() {
  this.largeArray.sort();
}

TypedArraySortBench.prototype.setup = function() {
  this.largeArray = new this.constructor(initialLargeFloat64Array);
}

TypedArraySortBench.prototype.tearDown = function() {
  for (var i = 0; i < size - 1; ++i) {
    if (this.largeArray[i] > this.largeArray[i+1]) {
      throw new TypeError("Unexpected result!\n" + this.largeArray);
    }
  }
  this.largeArray = void 0;
}

new BenchmarkSuite('SortIntTypes', [1000],
                   createBenchmarks(typedArrayIntConstructors));
new BenchmarkSuite('SortFloatTypes', [1000],
                   createBenchmarks(typedArrayFloatConstructors));

})();
