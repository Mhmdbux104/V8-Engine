// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-d8-web-snapshot-api --allow-natives-syntax

'use strict';

d8.file.execute('test/mjsunit/web-snapshot/web-snapshot-helpers.js');


(function TestSharedArrayBuffer() {
  function createObjects() {
    const growableArrayBuffer = new SharedArrayBuffer(5, {maxByteLength: 10});
    globalThis.growableArrayBuffer = growableArrayBuffer;
    const arrayBuffer = new SharedArrayBuffer(5);
    globalThis.arrayBuffer = arrayBuffer;
  }
  const { growableArrayBuffer, arrayBuffer } = takeAndUseWebSnapshot(createObjects, ['growableArrayBuffer', 'arrayBuffer']);
  assertEquals(growableArrayBuffer.byteLength, 5);
  assertEquals(growableArrayBuffer.maxByteLength, 10);
  assertTrue(growableArrayBuffer.growable);
  assertTrue(growableArrayBuffer instanceof SharedArrayBuffer);

  assertEquals(arrayBuffer.byteLength, 5);
  assertEquals(arrayBuffer.maxByteLength, 5);
  assertFalse(arrayBuffer.growable, false);
  assertTrue(arrayBuffer instanceof SharedArrayBuffer);
})()

(function TestArrayBuffer() {
  function createObjects() {
    const resizableArrayBuffer = new ArrayBuffer(5, {maxByteLength: 10});
    globalThis.resizableArrayBuffer = resizableArrayBuffer;
    const arrayBuffer = new ArrayBuffer(5);
    globalThis.arrayBuffer = arrayBuffer;
    const detachedArrayBuffer = new ArrayBuffer(5);
    const _ = detachedArrayBuffer.transfer(5);
    globalThis.detachedArrayBuffer = detachedArrayBuffer;
  }
  const { resizableArrayBuffer, arrayBuffer } = takeAndUseWebSnapshot(createObjects, ['resizableArrayBuffer', 'arrayBuffer', 'detachedArrayBuffer']);
  assertEquals(resizableArrayBuffer.byteLength, 5);
  assertEquals(resizableArrayBuffer.maxByteLength, 10);
  assertEquals(resizableArrayBuffer.resizable)
  assertTrue(resizableArrayBuffer instanceof ArrayBuffer);

  assertEquals(arrayBuffer.byteLength, 5);
  assertEquals(arrayBuffer.maxByteLength, 10);
  assertFalse(arrayBuffer.resizable)
  assertTrue(arrayBuffer instanceof ArrayBuffer);

  assertEquals(detachedArrayBuffer.byteLength, 0);
  assertEquals(detachedArrayBuffer.maxByteLength, 0);
})()
