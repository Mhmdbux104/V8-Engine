// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Files: tools/clusterfuzz/v8_mock.js
// Files: tools/clusterfuzz/v8_mock_archs.js
// Files: tools/clusterfuzz/v8_mock_webassembly.js

// Deterministic Math.random.
assertEquals(0.1, Math.random());
assertEquals(0.2, Math.random());
assertEquals(0.3, Math.random());

// Deterministic date.
assertEquals(1477662728698, Date.now());
assertEquals(1477662728701, Date.now());
assertEquals(1477662728705, new Date().getTime());

// Deterministic arguments in constructor keep working.
assertEquals(819167040000, new Date('December 17, 1995 03:24:00').getTime());

// Dummy performance methods.
assertEquals(1.2, performance.now());
assertEquals([], performance.measureMemory());

// Worker messages follow a predefined deterministic pattern.
const worker = new Worker(``, {type: 'string'});
assertEquals(0, worker.getMessage());
assertEquals(-1, worker.getMessage());

// NaN patterns in typed arrays are mocked out. Test that we get no
// difference between unoptimized and optimized code.
// Test passing NaNs to constructor.
function testConstructorNaNPattern(arrayType, pattern, from_value) {
  const expected = new Uint32Array(pattern);
  function create() {
    return new Uint32Array(new arrayType(from_value()).buffer);
  }
  %PrepareFunctionForOptimization(create);
  assertEquals(expected, create());
  %OptimizeFunctionOnNextCall(create);
  assertEquals(expected, create());
}
const getNaN = function () { return [-NaN]; };
const getNaNIterator = function () { return function*(){ yield* [-NaN]; }(); };
testConstructorNaNPattern(Float32Array, [1065353216], getNaN);
testConstructorNaNPattern(Float32Array, [1065353216], getNaNIterator);
testConstructorNaNPattern(Float64Array, [0,1072693248], getNaN);
testConstructorNaNPattern(Float64Array, [0,1072693248], getNaNIterator);

// Test assigning NaN.
function testAssignNaNPattern(arrayType, pattern) {
  const expected = new Uint32Array(pattern);
  function create() {
    const arr = new arrayType(1);
    arr[0] = -NaN;
    return new Uint32Array(arr.buffer);
  }
  %PrepareFunctionForOptimization(create);
  assertEquals(expected, create());
  %OptimizeFunctionOnNextCall(create);
  assertEquals(expected, create());
}
testAssignNaNPattern(Float32Array, [1065353216]);
testAssignNaNPattern(Float64Array, [0,1072693248]);

// Test passing NaN using set.
function testSetNaNPattern(arrayType, pattern) {
  const expected = new Uint32Array(pattern);
  function create() {
    const arr = new arrayType(1);
    arr.set([-NaN], 0);
    return new Uint32Array(arr.buffer);
  }
  %PrepareFunctionForOptimization(create);
  assertEquals(expected, create());
  %OptimizeFunctionOnNextCall(create);
  assertEquals(expected, create());
}
testSetNaNPattern(Float32Array, [1065353216]);
testSetNaNPattern(Float64Array, [0,1072693248]);

