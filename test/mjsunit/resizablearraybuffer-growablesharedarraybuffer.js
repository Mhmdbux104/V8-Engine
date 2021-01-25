// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

(function TestRABBasics() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

function resizeHelper(ab, value) {
  let resize_return_value = ab.resize(value);
  assertEquals(undefined, resize_return_value);
  assertEquals(value, ab.byteLength);
}

(function TestRABResizeToMax() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  resizeHelper(rab, 20);
})();

(function TestRABResizeToSameSize() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  resizeHelper(rab, 10);
})();

(function TestRABResizeToSmaller() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  resizeHelper(rab, 5);
})();

(function TestRABResizeToZero() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  resizeHelper(rab, 0);
})();

(function TestRABResizeMultipleTimes() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, rab.byteLength);
  let sizes = [15, 7, 0, 8, 20, 10];
  for (s of sizes) {
    resizeHelper(rab, s);
  }
})();

(function TestGSABBasics() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

(function TestGSABResizeToMax() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  resizeHelper(gsab, 20);
})();

(function TestGSABResizeToSameSize() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  resizeHelper(gsab, 10);
})();

(function TestGSABResizeToSmallerThrows() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  assertThrows(() => {gsab.resize(5)});
  assertEquals(10, gsab.byteLength);
})();

(function TestGSABResizeToZeroThrows() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  assertThrows(() => {gsab.resize(0)});
  assertEquals(10, gsab.byteLength);
})();

(function TestGSABResizeMultipleTimes() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  let sizes = [15, 7, 0, 8, 20, 10];
  for (s of sizes) {
    let current_size = gsab.byteLength;
    if (s < gsab.byteLength) {
      assertThrows(() => {gsab.resize(s)});
      assertEquals(current_size, gsab.byteLength);
    } else {
      resizeHelper(gsab, s);
    }
  }
})();

/*(function TestRABResizeBeyondMaxLength() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  assertThrows(() => { ab.resize(30); });
  assertEquals(10, ab.byteLength);
})();*/

// FIXME: add similar tests for GSAB

// FIXME: tests for the bytelength getter properties

// FIXME: add: no calling bytelength getter with wrong type of a buf
// FIXME: both old and new
// let bl_desc = Object.getOwnPropertyDescriptor(SharedArrayBuffer.prototype, 'byteLength');

// FIXME: multi-threading & growable; what if a thread wants to grow to 10 and another to 20 and the latter succeeds first - the thread wanting to grow to 10 should... fail?

// FIXME: tests for detached buffers

// FIXME: add a test which transmits GSAB to a different thread
