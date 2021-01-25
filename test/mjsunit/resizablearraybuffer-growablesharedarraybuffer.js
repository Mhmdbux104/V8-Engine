// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

(function TestRABBasics() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

(function TestRABResizeToMax() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  let resize_return_value = ab.resize(20);
  assertEquals(undefined, resize_return_value);
  assertEquals(20, ab.byteLength);
})();

/*(function TestRABResizeBeyondMaxLength() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  assertThrows(() => { ab.resize(30); });
  assertEquals(10, ab.byteLength);
})();*/

// FIXME: add similar tests for GSAB

// FIXME: add: no calling bytelength getter with wrong type of a buf
// FIXME: both old and new
// let bl_desc = Object.getOwnPropertyDescriptor(SharedArrayBuffer.prototype, 'byteLength');

// FIXME: multi-threading & growable; what if a thread wants to grow to 10 and another to 20 and the latter succeeds first - the thread wanting to grow to 10 should... fail?
