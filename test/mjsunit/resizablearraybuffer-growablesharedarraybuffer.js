// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

(function TestResizableArrayBufferBasics() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
})();

// FIXME: add: no calling bytelength getter with wrong type of a buf
// FIXME: both old and new
// let bl_desc = Object.getOwnPropertyDescriptor(SharedArrayBuffer.prototype, 'byteLength');
