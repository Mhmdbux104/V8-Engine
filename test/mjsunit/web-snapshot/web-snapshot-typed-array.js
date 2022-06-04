// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-d8-web-snapshot-api --allow-natives-syntax

'use strict';

d8.file.execute('test/mjsunit/web-snapshot/web-snapshot-helpers.js');

(function TestTypedArray() {
  function createObjects() {
    const int8Array = new Int8Array(3);
    for (let i = 0; i < 3; i++){
      int8Array[i] = i;
    }
    const uint8Array = new Uint8Array(3);
    for (let i = 0; i < 3; i++){
      uint8Array[i] = i;
    }
    const uint8ClampedArray = new Uint8ClampedArray(3);
    for (let i = 0; i < 3; i++){
      uint8ClampedArray[i] = i;
    }
    const int16Array = new Int16Array(3);
    for (let i = 0; i < 3; i++){
      int16Array[i] = i;
    }
    const uint16Array = new Uint16Array(3);
    for (let i = 0; i < 3; i++){
      uint16Array[i] = i;
    }
    const int32Array = new Int32Array(3);
    for (let i = 0; i < 3; i++){
      int32Array[i] = i;
    }
    const uint32Array = new Uint32Array(3);
    for (let i = 0; i < 3; i++){
      uint32Array[i] = i;
    }
    const float32Array = new Float32Array(3);
    for (let i = 0; i < 3; i++){
      float32Array[i] = i + 0.2;
    }
    const float64Array = new Float64Array(3);
    for (let i = 0; i < 3; i++){
      float64Array[i] = i + 0.2;
    }
    const bigInt64Array = new BigInt64Array(3);
    for (let i = 0; i < 3; i++){
      bigInt64Array[i] = BigInt(i);
    }
    const bigUint64Array = new BigUint64Array(3);
    for (let i = 0; i < 3; i++){
      bigUint64Array[i] = BigInt(i);
    }
    globalThis.int8Array = int8Array;
    globalThis.uint8Array = uint8Array;
    globalThis.uint8ClampedArray = uint8ClampedArray;
    globalThis.int16Array = int16Array;
    globalThis.uint16Array = uint16Array;
    globalThis.int32Array = int32Array;
    globalThis.uint32Array = uint32Array;
    globalThis.float32Array = float32Array;
    globalThis.float64Array = float64Array;
    globalThis.bigInt64Array = bigInt64Array;
    globalThis.bigUint64Array = bigUint64Array;

  }
  const { int8Array, uint8Array, uint8ClampedArray, int16Array, uint16Array,
  int32Array, uint32Array, float32Array, float64Array, bigInt64Array, bigUint64Array } = takeAndUseWebSnapshot(createObjects, [
    'int8Array', 'uint8Array', 'uint8ClampedArray', 'int16Array', 'uint16Array',
    'int32Array', 'uint32Array', 'float32Array', 'float64Array', 'bigInt64Array',
    'bigUint64Array'
  ]);
  for (let i = 0; i < 3; i++){
    assertEquals(int8Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(uint8Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(uint8ClampedArray[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(int16Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(uint16Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(int32Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(uint32Array[i], i);
  }
  for (let i = 0; i < 3; i++){
    assertEqualsDelta(float32Array[i], i + 0.2);
  }
  for (let i = 0; i < 3; i++){
    assertEqualsDelta(float64Array[i], i + 0.2);
  }
  for (let i = 0; i < 3; i++){
    assertEquals(bigInt64Array[i], BigInt(i));
  }
  for (let i = 0; i < 3; i++){
    assertEquals(bigUint64Array[i], BigInt(i));
  }
})();


(function TestUint8Array() {
  function createObjects() {
    const array = new Uint8Array([-1, 2, 256]);
    globalThis.array = array;
  }
  const { array } = takeAndUseWebSnapshot(createObjects, ['array']);
  assertEquals(array[0], 255);
  assertEquals(array[1], 2);
  assertEquals(array[2], 0);
})();
