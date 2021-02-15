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
  const gsab = new GrowableSharedArrayBuffer(40, 80);

  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const ta = new ctor(gsab, 0, 3);
    assertEquals(gsab, ta.buffer);
    assertEquals(3, ta.length);
    assertEquals(3 * byte_size, ta.byteLength);

    const ta_with_offset = new ctor(gsab, 2 * byte_size, 3);
    assertEquals(gsab, ta_with_offset.buffer);
    assertEquals(3, ta_with_offset.length);
    assertEquals(3 * byte_size, ta_with_offset.byteLength);
  }
})();

(function ConstructInvalid() {
  const gsab = new GrowableSharedArrayBuffer(40, 80);

  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    // Length too big.
    assertThrows(() => { new ctor(gsab, 0, 40 / byte_size + 1); }, RangeError);

    // Offset too close to the end.
    assertThrows(() => { new ctor(gsab, 40 - byte_size, 2); }, RangeError);

    // Offset beyond end.
    assertThrows(() => { new ctor(gsab, 40, 1); }, RangeError);

    if (byte_size > 1) {
      // Offset not a multiple of byte_size.
      assertThrows(() => { new ctor(gsab, 1, 1); }, RangeError);
    }
  }

  // Verify the error messages.
  assertThrows(() => { new Int16Array(gsab, 1, 1); }, RangeError,
               /start offset of Int16Array should be a multiple of 2/);

  assertThrows(() => { new Int16Array(gsab, 38, 2); }, RangeError,
               /Invalid typed array length: 2/);
})();

(function TypedArrayLengthWhenGrown1() {
  const gsab = new GrowableSharedArrayBuffer(16, 40);

  // Create TAs which cover the bytes 0-7.
  let tas_and_lengths = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const length = 8 / byte_size;
    tas_and_lengths.push([new ctor(gsab, 0, length), length, byte_size]);
  }

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  gsab.resize(20);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  gsab.resize(40);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }
})();

// The previous test with offsets.
(function TypedArrayLengthWhenGrown2() {
  const gsab = new GrowableSharedArrayBuffer(20, 40);

  // Create TAs which cover the bytes 8-15.
  let tas_and_lengths = [];
  for ([ctor, byte_size] of ctors_and_byte_sizes) {
    const length = 8 / byte_size;
    tas_and_lengths.push([new ctor(gsab, 8, length), length, byte_size]);
  }

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  gsab.resize(20);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }

  gsab.resize(40);

  for ([ta, length, byte_size] of tas_and_lengths) {
    assertEquals(length, ta.length);
    assertEquals(length * byte_size, ta.byteLength);
  }
})();

// FIXME: test all typedarray funcs (bytelength, length, buffer...)
// FIXME: length tracking
// FIXME: see which tests we have for typedarrays and repurpose them
// FIXME: what happens if we try to set the offset or length of the TA afterwards?
// FIXME: storing non-index properties into the TAs & reading them
// FIXME: having a TA somewhere in the prototype chain and then it goes invalid -> make sure the handler is invalidated! (Probably it isn't!)
// Does the lookup continue above? (For indices, no, for other properties, yes.)
// FIXME: test length tracking where the element size is not a multiple
