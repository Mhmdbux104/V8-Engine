// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Files: tools/clusterfuzz/v8_mock.js
// Files: tools/clusterfuzz/v8_mock_archs.js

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

