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

// NaN patterns in typed arrays are mocked out.
function testNaNPattern(from_value) {
  function foo() {
    return new Uint8Array(new Float64Array(from_value()).buffer);
  }
  %PrepareFunctionForOptimization(foo);
  assertEquals(new Uint8Array([0,0,0,0,0,0,240,63]), foo());
  %OptimizeFunctionOnNextCall(foo);
  // Without mocking it would be [0,0,0,0,0,0,248,127] with turbofan.
  assertEquals(new Uint8Array([0,0,0,0,0,0,240,63]), foo());
}

testNaNPattern(function () { return [-NaN]; });
testNaNPattern(function () { return function*(){ yield* [-NaN]; }(); });

// Worker messages follow a predefined deterministic pattern.
var w = new Worker(``, {type: 'string'});
assertEquals(0, w.getMessage());
assertEquals(-1, w.getMessage());

let typedArrayTypes = [
  [1, Int8Array],
  [1, Uint8Array],
  [1, Uint8ClampedArray],
  [2, Int16Array],
  [2, Uint16Array],
  [4, Int32Array],
  [4, Uint32Array],
  [8, BigInt64Array],
  [8, BigUint64Array],
  [4, Float32Array],
  [8, Float64Array],
];

const buffer = new ArrayBuffer(1048576);
const arr = new Float32Array(buffer);

print(arr.length);
arr.set([1,1,1,1], 0);
print(arr.byteLength);
print(arr);

for (let typedArrayConfig of typedArrayTypes) {
  const multiplier = typedArrayConfig[0];
  const typedArrayType = typedArrayConfig[1];
  const maxBuffer = 1048576 / multiplier;
  const maxIndex = 1048576 / multiplier;
  const buffer = new ArrayBuffer(1048576);
  const arr = new typedArrayType(buffer);
  //arr.set([1], maxBuffer + 1); 
  assertEquals(1048576, arr.byteLength, typedArrayType.name);
  assertEquals(maxBuffer, arr.length, typedArrayType.name);
  //assertEquals(1, arr[16384], typedArrayType.name);
  //assertEquals(0, arr[16384 - 1], typedArrayType.name);
}


