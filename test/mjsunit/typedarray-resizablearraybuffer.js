// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

function TypedArrayToString(ta) {
  let s = 'length ' + ta.length + ', data:';
  for (let i = 0; i < ta.length; ++i) {
    s += ' ' + ta[i];
  }
  return s;
}

// FIXME: add offset to this test and to the ones below
(function TestTypedArrayBasics() {
  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(rab, i8a.buffer);
  //assertEquals(4, i8a.length);
  assertEquals(4, i8a.byteLength);

  let i16a = new Int16Array(rab, 0, 4);
  assertEquals(rab, i16a.buffer);
  //assertEquals(4, i16a.length);
  assertEquals(8, i16a.byteLength);
})();

// FIXME: add .length to this test
(function TestTypedArrayResizedOutOfScope() {
  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(rab, i8a.buffer);
  assertEquals(4, i8a.byteLength);

  rab.resize(2);
  assertEquals(0, i8a.byteLength);

  rab.resize(4);
  assertEquals(4, i8a.byteLength);

  rab.resize(40);
  assertEquals(4, i8a.byteLength);
})();

// FIXME: construct a buffer which is out of bounds from the start

// FIXME: test non-zero-offset arrays similarly too


// FIXME: test getting [0] etc even if the length returns 0. Verify they return 0.

// FIXME: test too big TA out of bounds right from the start (also what happens with regular AB / SAB)?
/*
(function TestInvalidAccess() {
  let rab = new ResizableArrayBuffer(4, 40);
  let ta = new Int8Array(rab, 0, 4);
  for (let i = 0; i < 4; ++i) {
      ta[i] = i;
  }

  assertEquals('length 4, data: 0 1 2 3', TypedArrayToString(ta));

  rab.resize(2);

  assertEquals('length 0, data:', TypedArrayToString(ta));
})();
*/
// FIXME: test all typedarray funcs (bytelength, length, buffer...)
// FIXME: invalid access becomes valid again

// FIXME: with non-zero offsets

// FIXME: length tracking

// FIXME: see which tests we have for typedarrays and repurpose them

// FIXME: test constructing a too big TA - does it become live if the backing buffer is resized?

// FIXME: what happens if we try to set the offset or length of the TA afterwards?

// FIXME: length checks in store IC too (trying to store when shrunk)
