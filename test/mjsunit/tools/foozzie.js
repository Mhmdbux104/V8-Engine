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
var w = new Worker(``, {type: 'string'});
assertEquals(0, w.getMessage());
assertEquals(-1, w.getMessage());

// NaN patterns in typed arrays are mocked out. Test that we get no
// difference between unoptimized and optimized code.
// Test passing NaNs to constructor.
function testConstructorNaNPattern(arrayType, pattern, from_value) {
  let expected = new Uint32Array(pattern);
  function create() {
    return new Uint32Array(new arrayType(from_value()).buffer);
  }
  %PrepareFunctionForOptimization(create);
  assertEquals(expected, create());
  %OptimizeFunctionOnNextCall(create);
  assertEquals(expected, create());
}
let getNaN = function () { return [-NaN]; };
let getNaNIterator = function () { return function*(){ yield* [-NaN]; }(); };
testConstructorNaNPattern(Float32Array, [1065353216], getNaN);
testConstructorNaNPattern(Float32Array, [1065353216], getNaNIterator);
testConstructorNaNPattern(Float64Array, [0,1072693248], getNaN);
testConstructorNaNPattern(Float64Array, [0,1072693248], getNaNIterator);

// Test assigning NaN.
function testAssignNaNPattern(arrayType, pattern) {
  let expected = new Uint32Array(pattern);
  function create() {
    let arr = new arrayType(1);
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
  let expected = new Uint32Array(pattern);
  function create() {
    let arr = new arrayType(1);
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

// Max typed array length is mocked out across architecture comparison.
let typedArrayTypes = [
  [1, 1, Int8Array],
  [1, 1, Uint8Array],
  [1, 1, Uint8ClampedArray],
  [2, 1, Int16Array],
  [2, 1, Uint16Array],
  [4, 1, Int32Array],
  [4, 1, Uint32Array],
  [8, 1n, BigInt64Array],
  [8, 1n, BigUint64Array],
  [4, 1, Float32Array],
  [8, 1, Float64Array],
];

for (let typedArrayConfig of typedArrayTypes) {
  const multiplier = typedArrayConfig[0];
  const toSet = typedArrayConfig[1];
  const typedArrayType = typedArrayConfig[2];
  const maxBuffer = 1048576;
  const maxView = maxBuffer / multiplier;
  const maxOffset = maxBuffer / 64;
  const buffer = new ArrayBuffer(maxBuffer);
  const arr = new typedArrayType(buffer);
  arr.set([toSet], maxOffset + 1); 
  assertEquals(maxBuffer, arr.byteLength, typedArrayType.name);
  assertEquals(maxView, arr.length, typedArrayType.name);
  assertEquals(toSet, arr[maxOffset], typedArrayType.name);
  assertEquals(0, Number(arr[maxOffset - 1]), typedArrayType.name);
}

