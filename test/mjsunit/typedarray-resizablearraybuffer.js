// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab --allow-natives-syntax

function TypedArrayToString(ta) {
  let s = 'length ' + ta.length + ', data:';
  for (let i = 0; i < ta.length; ++i) {
    s += ' ' + ta[i];
  }
  return s;
}

// FIXME: add offset to this test and to the ones below
(function TypedArrayBasics() {
  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(rab, i8a.buffer);
  assertEquals(4, i8a.length);
  assertEquals(4, i8a.byteLength);

  let i16a = new Int16Array(rab, 0, 4);
  assertEquals(rab, i16a.buffer);
  assertEquals(4, i16a.length);
  assertEquals(8, i16a.byteLength);
})();

(function TypedArrayLengthWhenResizedOutOfScope() {
  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(rab, i8a.buffer);
  assertEquals(4, i8a.byteLength);
  assertEquals(4, i8a.length);

  rab.resize(2);
  assertEquals(0, i8a.byteLength);
  assertEquals(0, i8a.length);

  rab.resize(4);
  assertEquals(4, i8a.byteLength);
  assertEquals(4, i8a.length);

  rab.resize(40);
  assertEquals(4, i8a.byteLength);
  assertEquals(4, i8a.length);
  // FIXME: non-offset-0 test
  // FIXME: byte length != length case
  // FIXME: this test but with %ArrayBufferDetach
})();

// FIXME: construct a TA which is out of bounds from the start

(function AccessOutOfScopeTypedArray() {
  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);

  // Initial values
  for (let i = 0; i < 4; ++i) {
    assertEquals(0, i8a[i]);
  }

  // Normal write
  for (let i = 0; i < 4; ++i) {
    i8a[i] = i;
  }

  // Normal read
  for (let i = 0; i < 4; ++i) {
    assertEquals(i, i8a[i]);
  }

  rab.resize(2);

  // OOB read
  for (let i = 0; i < 4; ++i) {
    assertEquals(undefined, i8a[i]);
  }

  // FIXME: should OOB write throw?

  // OOB write (has no effect)
  for (let i = 0; i < 4; ++i) {
    i8a[i] = 10;
  }

  rab.resize(4);

  // Normal read
  for (let i = 0; i < 4; ++i) {
    assertEquals(i, i8a[i]);
  }

  rab.resize(40);

  // Normal read
  for (let i = 0; i < 4; ++i) {
    assertEquals(i, i8a[i]);
  }
})();

(function LoadFromOutOfScopeTypedArrayWithFeedback() {
  function ReadElement2(ta) {
    return ta[2];
  }
  %EnsureFeedbackVectorForFunction(ReadElement2);

  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(0, ReadElement2(i8a));

  // Normal write
  for (let i = 0; i < 4; ++i) {
    i8a[i] = i;
  }

  // Normal read
  assertEquals(2, ReadElement2(i8a));

  rab.resize(2);

  // OOB read
  assertEquals(undefined, ReadElement2(i8a));

  rab.resize(4);

  // Normal read
  assertEquals(2, ReadElement2(i8a));

  rab.resize(40);

  // Normal read
  assertEquals(2, ReadElement2(i8a));
})();
// FIXME: add the opt version of this test.

(function StoreToOutOfScopeTypedArrayWithFeedback() {
  function WriteElement2(ta, i) {
    ta[2] = i;
  }
  %EnsureFeedbackVectorForFunction(WriteElement2);

  let rab = new ResizableArrayBuffer(16, 40);

  let i8a = new Int8Array(rab, 0, 4);
  assertEquals(0, i8a[2]);

  // Normal write
  WriteElement2(i8a, 3);

  // Normal read
  assertEquals(3, i8a[2]);

  rab.resize(2);

  // OOB write (has no effect)
  WriteElement2(i8a, 4);

  rab.resize(4);

  // Normal read
  assertEquals(3, i8a[2]);

  // Normal write
  WriteElement2(i8a, 5);

  rab.resize(40);

  // Normal read
  assertEquals(5, i8a[2]);
})();
// FIXME: add the opt version of this test.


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

// FIXME: storing non-index properties into the TAs & reading them

// FIXME: having a TA somewhere in the prototype chain and then it goes invalid -> make sure the handler is invalidated! (Probably it isn't!)

// Does the lookup continue above? (For indices, no, for other properties, yes.)

// FIXME: test length tracking where the element size is not a multiple