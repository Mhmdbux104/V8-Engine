// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab --allow-natives-syntax

const ctors_and_byte_sizes = [
  [Uint8Array, 1],
  [Int8Array, 1],
  [Uint16Array, 2],
  [Int16Array, 2],
  [Int32Array, 4],
  [Float32Array, 4],
  [Float64Array, 8],
  [Uint8ClampedArray, 1],
  [BigUint64Array, 8],
  [BigInt64Array, 8]
];

(function TypedArrayLengthAndByteLength() {
  const rab = new ResizableArrayBuffer(40, 80);

  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const ta = new ctor(rab, 0, 3);
    assertEquals(rab, ta.buffer);
    assertEquals(3, ta.length);
    assertEquals(3 * byte_size, ta.byteLength);

    const empty_ta = new ctor(rab, 0, 0);
    assertEquals(rab, empty_ta.buffer);
    assertEquals(0, empty_ta.length);
    assertEquals(0, empty_ta.byteLength);

    const ta_with_offset = new ctor(rab, 2 * byte_size, 3);
    assertEquals(rab, ta_with_offset.buffer);
    assertEquals(3, ta_with_offset.length);
    assertEquals(3 * byte_size, ta_with_offset.byteLength);

    const empty_ta_with_offset = new ctor(rab, 2 * byte_size, 0);
    assertEquals(rab, empty_ta_with_offset.buffer);
    assertEquals(0, empty_ta_with_offset.length);
    assertEquals(0, empty_ta_with_offset.byteLength);

    const length_tracking_ta = new ctor(rab);
    assertEquals(rab, length_tracking_ta.buffer);
    assertEquals(40 / byte_size, length_tracking_ta.length);
    assertEquals(40, length_tracking_ta.byteLength);

    const offset = 8;
    const length_tracking_ta_with_offset = new ctor(rab, offset);
    assertEquals(rab, length_tracking_ta_with_offset.buffer);
    assertEquals((40 - offset) / byte_size,
                 length_tracking_ta_with_offset.length);
    assertEquals(40 - offset, length_tracking_ta_with_offset.byteLength);

    const empty_length_tracking_ta_with_offset = new ctor(rab, 40);
    assertEquals(rab, empty_length_tracking_ta_with_offset.buffer);
    assertEquals(0, empty_length_tracking_ta_with_offset.length);
    assertEquals(0, empty_length_tracking_ta_with_offset.byteLength);
  }
})();

(function ConstructInvalid() {
  const rab = new ResizableArrayBuffer(40, 80);

  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    // Length too big.
    assertThrows(() => { new ctor(rab, 0, 40 / byte_size + 1); }, RangeError);

    // Offset too close to the end.
    assertThrows(() => { new ctor(rab, 40 - byte_size, 2); }, RangeError);

    // Offset beyond end.
    assertThrows(() => { new ctor(rab, 40, 1); }, RangeError);

    if (byte_size > 1) {
      // Offset not a multiple of byte_size.
      assertThrows(() => { new ctor(rab, 1, 1); }, RangeError);
      assertThrows(() => { new ctor(rab, 1); }, RangeError);
    }
  }

  // Verify the error messages.
  assertThrows(() => { new Int16Array(rab, 1, 1); }, RangeError,
               /start offset of Int16Array should be a multiple of 2/);

  assertThrows(() => { new Int16Array(rab, 38, 2); }, RangeError,
               /Invalid typed array length: 2/);
})();

(function TypedArrayLengthWhenResizedOutOfScope1() {
  const rab = new ResizableArrayBuffer(16, 40);

  // Create TAs which cover the bytes 0-7.
  let tas_and_lengths = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const length = 8 / byte_size;
    tas_and_lengths.push([new ctor(rab, 0, length), length, byte_size]);
  }

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  rab.resize(2);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  // Resize the rab so that it just barely covers the needed 8 bytes.
  rab.resize(8);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  rab.resize(40);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  // FIXME: this test but with %ArrayBufferDetach
})();

// The previous test with offsets.
(function TypedArrayLengthWhenResizedOutOfScope2() {
  const rab = new ResizableArrayBuffer(20, 40);

  // Create TAs which cover the bytes 8-15.
  let tas_and_lengths = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const length = 8 / byte_size;
    tas_and_lengths.push([new ctor(rab, 8, length), length, byte_size]);
  }

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  rab.resize(10);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  // Resize the rab so that it just barely covers the needed 8 bytes.
  rab.resize(16);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  rab.resize(40);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  // FIXME: this test but with %ArrayBufferDetach
})();

(function LengthTracking1() {
  const rab = new ResizableArrayBuffer(16, 40);

  let tas = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    tas.push([new ctor(rab), byte_size]);
  }

  for ([ta, byte_size] of tas) {
    assertEquals(16 / byte_size, ta.length);
    assertEquals(16, ta.byteLength);
  }

  rab.resize(40);
  for ([ta, byte_size] of tas) {
    assertEquals(40 / byte_size, ta.length);
    assertEquals(40, ta.byteLength);
  }

  // Resize to a number which is not a multiple of all byte_lengths.
  rab.resize(20);
  for ([ta, byte_size] of tas) {
    const expected_length = Math.floor(20 / byte_size);
    assertEquals(expected_length, ta.length);
    assertEquals(20, ta.byteLength);
  }

  rab.resize(1);

  for ([ta, byte_size] of tas) {
    if (byte_size == 1) {
      assertEquals(1, ta.length);
      assertEquals(1, ta.byteLength);
    } else {
      assertEquals(0, ta.length);
      assertEquals(1, ta.byteLength);
    }
  }

  rab.resize(0);

  for ([ta, byte_size] of tas) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  rab.resize(8);

  for ([ta, byte_size] of tas) {
    assertEquals(8 / byte_size, ta.length);
    assertEquals(8, ta.byteLength);
  }

  rab.resize(40);

  for ([ta, byte_size] of tas) {
    assertEquals(40 / byte_size, ta.length);
    assertEquals(40, ta.byteLength);
  }

  // FIXME: this test but with %ArrayBufferDetach
})();

// The previous test with offsets.
(function LengthTracking2() {
  const rab = new ResizableArrayBuffer(16, 40);

  const offset = 8;
  let tas = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    tas.push([new ctor(rab, offset), byte_size]);
  }

  for ([ta, byte_size] of tas) {
    assertEquals((16 - offset) / byte_size, ta.length);
    assertEquals(16 - offset, ta.byteLength);
  }

  rab.resize(40);
  for ([ta, byte_size] of tas) {
    assertEquals((40 - offset) / byte_size, ta.length);
    assertEquals(40 - offset, ta.byteLength);
  }

  // Resize to a number which is not a multiple of all byte_lengths.
  rab.resize(20);
  for ([ta, byte_size] of tas) {
    const expected_length = Math.floor((20 - offset)/ byte_size);
    assertEquals(expected_length, ta.length);
    assertEquals(20 - offset, ta.byteLength);
  }

  // Resize so that all TypedArrays go out of scope (because of the offset).
  rab.resize(7);

  for ([ta, byte_size] of tas) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  rab.resize(0);

  for ([ta, byte_size] of tas) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  rab.resize(8);

  for ([ta, byte_size] of tas) {
    assertEquals(0, ta.length);
    assertEquals(0, ta.byteLength);
  }

  rab.resize(40);

  for ([ta, byte_size] of tas) {
    assertEquals((40 - offset) / byte_size, ta.length);
    assertEquals(40 - offset, ta.byteLength);
  }

  // FIXME: this test but with %ArrayBufferDetach
})();

(function AccessOutOfScopeTypedArray() {
  const rab = new ResizableArrayBuffer(16, 40);

  const i8a = new Int8Array(rab, 0, 4);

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

  const rab = new ResizableArrayBuffer(16, 40);

  const i8a = new Int8Array(rab, 0, 4);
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

  const rab = new ResizableArrayBuffer(16, 40);

  const i8a = new Int8Array(rab, 0, 4);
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

// FIXME: test all typedarray funcs (bytelength, length, buffer...)
// FIXME: see which tests we have for typedarrays and repurpose them
// FIXME: what happens if we try to set the offset or length of the TA afterwards?
// FIXME: storing non-index properties into the TAs & reading them
// FIXME: having a TA somewhere in the prototype chain and then it goes invalid -> make sure the handler is invalidated! (Probably it isn't!)
// Does the lookup continue above? (For indices, no, for other properties, yes.)
// FIXME: test length tracking where the element size is not a multiple
// FIXME: constructing a TA when the rab is already detached
