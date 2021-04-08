// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab --allow-natives-syntax

function resizeHelper(ab, value) {
  const resize_return_value = ab.resize(value);
  assertEquals(undefined, resize_return_value);
  assertEquals(value, ab.byteLength);
}

(function TestRABBasics() {
  const rab = new ResizableArrayBuffer(10, 20);
  assertTrue(rab instanceof ResizableArrayBuffer);
  assertFalse(rab instanceof GrowableSharedArrayBuffer);
  assertFalse(rab instanceof ArrayBuffer);
  assertFalse(rab instanceof SharedArrayBuffer);
  assertEquals(10, rab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

(function TestRABCtorOperationOrder() {
  let log = '';
  const mock_length = {valueOf: function() { log += 'valueof length, '; return 10; }};
  const mock_max_length = {valueOf: function() { log += 'valueof max_length, '; return 10; }};
  new ResizableArrayBuffer(mock_length, mock_max_length);

  assertEquals('valueof length, valueof max_length, ', log);
})();

(function TestGSABCtorOperationOrder() {
  let log = '';
  const mock_length = {valueOf: function() { log += 'valueof length, '; return 10; }};
  const mock_max_length = {valueOf: function() { log += 'valueof max_length, '; return 10; }};
  new ResizableArrayBuffer(mock_length, mock_max_length);

  assertEquals('valueof length, valueof max_length, ', log);
})();

(function TestByteLengthGetterReceiverChecks() {
  const ab_getter = Object.getOwnPropertyDescriptor(
      ArrayBuffer.prototype, 'byteLength').get;
  const sab_getter = Object.getOwnPropertyDescriptor(
      SharedArrayBuffer.prototype, 'byteLength').get;
  const rab_getter = Object.getOwnPropertyDescriptor(
      ResizableArrayBuffer.prototype, 'byteLength').get;
  const gsab_getter = Object.getOwnPropertyDescriptor(
      GrowableSharedArrayBuffer.prototype, 'byteLength').get;

  const ab = new ArrayBuffer(40);
  const sab = new SharedArrayBuffer(40);
  const rab = new ResizableArrayBuffer(40, 40);
  const gsab = new GrowableSharedArrayBuffer(40, 40);

  assertEquals(40, ab_getter.call(ab));
  assertEquals(40, sab_getter.call(sab));
  assertEquals(40, rab_getter.call(rab));
  assertEquals(40, gsab_getter.call(gsab));

  assertThrows(() => { ab_getter.call(sab);});
  assertThrows(() => { ab_getter.call(rab);});
  assertThrows(() => { ab_getter.call(gsab);});

  assertThrows(() => { sab_getter.call(ab);});
  assertThrows(() => { sab_getter.call(rab);});
  assertThrows(() => { sab_getter.call(gsab);});

  assertThrows(() => { rab_getter.call(ab);});
  assertThrows(() => { rab_getter.call(sab);});
  assertThrows(() => { rab_getter.call(gsab);});

  assertThrows(() => { gsab_getter.call(ab);});
  assertThrows(() => { gsab_getter.call(sab);});
  assertThrows(() => { gsab_getter.call(rab);});
})();

// FIXME: similar things for the max bytelength getter if it's a thing

(function TestResizeAndGrowReceiverChecks() {
  const rab_resize = ResizableArrayBuffer.prototype.resize;
  const gsab_resize = GrowableSharedArrayBuffer.prototype.resize; // FIXME: grow

  const ab = new ArrayBuffer(40);
  const sab = new SharedArrayBuffer(40);
  const rab = new ResizableArrayBuffer(10, 40);
  const gsab = new GrowableSharedArrayBuffer(10, 40);

  rab_resize.call(rab, 20);
  gsab_resize.call(gsab, 20);
  assertThrows(() => { rab_resize.call(ab, 30);});
  assertThrows(() => { rab_resize.call(sab, 30);});
  assertThrows(() => { rab_resize.call(gsab, 30);});

  assertThrows(() => { gsab_resize.call(ab, 30);});
  assertThrows(() => { gsab_resize.call(sab, 30);});
  assertThrows(() => { gsab_resize.call(rab, 30);});
})();

(function TestRABResizeToMax() {
  const rab = new ResizableArrayBuffer(10, 20);
  resizeHelper(rab, 20);
})();

(function TestRABResizeToSameSize() {
  const rab = new ResizableArrayBuffer(10, 20);
  resizeHelper(rab, 10);
})();

(function TestRABResizeToSmaller() {
  const rab = new ResizableArrayBuffer(10, 20);
  resizeHelper(rab, 5);
})();

(function TestRABResizeToZero() {
  const rab = new ResizableArrayBuffer(10, 20);
  resizeHelper(rab, 0);
})();

(function TestRABResizeMultipleTimes() {
  const rab = new ResizableArrayBuffer(10, 20);
  const sizes = [15, 7, 7, 0, 8, 20, 20, 10];
  for (s of sizes) {
    resizeHelper(rab, s);
  }
})();

(function TestResizeParameters() {
  const rab = new ResizableArrayBuffer(10, 20);
  rab.resize('15');
  assertEquals(15, rab.byteLength);
  rab.resize({valueOf: function() { return 16; }});
  assertEquals(16, rab.byteLength);
  rab.resize(17.9);
  assertEquals(17, rab.byteLength);
})();

(function TestInvalidResizeParameters() {
  const rab = new ResizableArrayBuffer(10, 20);
  assertThrows(() => { rab.resize(-1) }, RangeError);
  assertThrows(() => { rab.resize({valueOf: function() {
      throw new Error('length param'); }})});
  assertEquals(10, rab.byteLength);

  // Various non-numbers are converted to NaN which is treated as 0.
  rab.resize('string');
  assertEquals(0, rab.byteLength);
  rab.resize();
  assertEquals(0, rab.byteLength);
})();
// FIXME: test that just above max byte length throws

(function TestResizeDetached() {
  const rab = new ResizableArrayBuffer(10, 20);
  %ArrayBufferDetach(rab);
  assertThrows(() => { rab.resize(15) }, TypeError);
})();

// FIXME: test that stuff is initialized to 0 after grow. After resizing, does the memory keep its old values?

(function TestGSABBasics() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertFalse(gsab instanceof ResizableArrayBuffer);
  assertTrue(gsab instanceof GrowableSharedArrayBuffer);
  assertFalse(gsab instanceof ArrayBuffer);
  assertFalse(gsab instanceof SharedArrayBuffer);
  assertEquals(10, gsab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

(function TestGSABResizeToMax() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  resizeHelper(gsab, 20);
})();

(function TestGSABResizeToSameSize() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  resizeHelper(gsab, 10);
})();

(function TestGSABResizeToSmallerThrows() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  assertThrows(() => {gsab.resize(5)});
  assertEquals(10, gsab.byteLength);
})();

(function TestGSABResizeToZeroThrows() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  assertThrows(() => {gsab.resize(0)});
  assertEquals(10, gsab.byteLength);
})();

(function TestGSABResizeMultipleTimes() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  const sizes = [15, 7, 7, 0, 8, 20, 20, 10];
  for (s of sizes) {
    const current_size = gsab.byteLength;
    if (s < gsab.byteLength) {
      assertThrows(() => {gsab.resize(s)});
      assertEquals(current_size, gsab.byteLength);
    } else {
      resizeHelper(gsab, s);
    }
  }
})();

(function TestGrowParameters() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  gsab.resize('15');
  assertEquals(15, gsab.byteLength);
  gsab.resize({valueOf: function() { return 16; }});
  assertEquals(16, gsab.byteLength);
  gsab.resize(17.9);
  assertEquals(17, gsab.byteLength);
})();

(function TestInvalidGrowParameters() {
  const gsab = new GrowableSharedArrayBuffer(0, 20);
  assertThrows(() => { gsab.resize(-1) }, RangeError);
  assertThrows(() => { gsab.resize({valueOf: function() {
      throw new Error('length param'); }})});
  assertEquals(0, gsab.byteLength);

  // Various non-numbers are converted to NaN which is treated as 0.
  gsab.resize('string');
  assertEquals(0, gsab.byteLength);
  gsab.resize();
  assertEquals(0, gsab.byteLength);
})();
// FIXME: test that just above max byte length throws

(function ResizeGSABOnADifferentThread() {
  const gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  function workerCode() {
    function assert(thing) {
      if (!thing) {
        postMessage('error');
      }
    }
    onmessage = function(params) {
      const gsab = params.gsab;
      assert(!(gsab instanceof ResizableArrayBuffer));
      assert(gsab instanceof GrowableSharedArrayBuffer);
      assert(!(gsab instanceof ArrayBuffer));
      assert(!(gsab instanceof SharedArrayBuffer));
      assert(10 == gsab.byteLength);
      gsab.resize(15);
      postMessage('ok');
    }
  }
  const w = new Worker(workerCode, {type: 'function'});
  w.postMessage({gsab: gsab});
  assertEquals('ok', w.getMessage());
  assertEquals(15, gsab.byteLength);
})();

/*(function TestRABResizeBeyondMaxLength() {
  const ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  assertThrows(() => { ab.resize(30); });
  assertEquals(10, ab.byteLength);
})();*/

// FIXME: add similar tests for GSAB

// FIXME: tests for the bytelength getter properties

// FIXME: multi-threading & growable; what if a thread wants to grow to 10 and another to 20 and the latter succeeds first - the thread wanting to grow to 10 should... fail?

// FIXME: tests for detached buffers

// FIXME: transmitting array buffer views, typedarrays and rabs.
