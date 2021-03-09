// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

function resizeHelper(ab, value) {
  let resize_return_value = ab.resize(value);
  assertEquals(undefined, resize_return_value);
  assertEquals(value, ab.byteLength);
}

(function TestRABBasics() {
  let rab = new ResizableArrayBuffer(10, 20);
  assertTrue(rab instanceof ResizableArrayBuffer);
  assertFalse(rab instanceof GrowableSharedArrayBuffer);
  assertFalse(rab instanceof ArrayBuffer);
  assertFalse(rab instanceof SharedArrayBuffer);
  assertEquals(10, rab.byteLength);
  // FIXME: add maxByteLength (meh, do we need to store the user-provided one?
  // would be useful to return the "in-place growable length" instead.
})();

(function TestByteLengthGetterReceiverChecks() {
  let ab_getter = Object.getOwnPropertyDescriptor(ArrayBuffer.prototype, 'byteLength').get;
  let sab_getter = Object.getOwnPropertyDescriptor(SharedArrayBuffer.prototype, 'byteLength').get;
  let rab_getter = Object.getOwnPropertyDescriptor(ResizableArrayBuffer.prototype, 'byteLength').get;
  let gsab_getter = Object.getOwnPropertyDescriptor(GrowableSharedArrayBuffer.prototype, 'byteLength').get;

  let ab = new ArrayBuffer(40);
  let sab = new SharedArrayBuffer(40);
  let rab = new ResizableArrayBuffer(40, 40);
  let gsab = new GrowableSharedArrayBuffer(40, 40);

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

(function TestReceiverReceiverChecks() {
  let rab_resize = ResizableArrayBuffer.prototype.resize;
  let gsab_resize = GrowableSharedArrayBuffer.prototype.resize;

  let ab = new ArrayBuffer(40);
  let sab = new SharedArrayBuffer(40);
  let rab = new ResizableArrayBuffer(10, 40);
  let gsab = new GrowableSharedArrayBuffer(10, 40);

  rab_resize.call(rab, 20);
  gsab_resize.call(gsab, 20);
  assertThrows(() => { rab_resize.call(ab);});
  assertThrows(() => { rab_resize.call(sab);});
  assertThrows(() => { rab_resize.call(gsab);});

  assertThrows(() => { gsab_resize.call(ab);});
  assertThrows(() => { gsab_resize.call(sab);});
  assertThrows(() => { gsab_resize.call(rab);});
})();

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
  let sizes = [15, 7, 7, 0, 8, 20, 20, 10];
  for (s of sizes) {
    resizeHelper(rab, s);
  }
})();

(function TestGSABBasics() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertFalse(gsab instanceof ResizableArrayBuffer);
  assertTrue(gsab instanceof GrowableSharedArrayBuffer);
  assertFalse(gsab instanceof ArrayBuffer);
  assertFalse(gsab instanceof SharedArrayBuffer);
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
  let sizes = [15, 7, 7, 0, 8, 20, 20, 10];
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

(function ResizeGSABOnADifferentThread() {
  let gsab = new GrowableSharedArrayBuffer(10, 20);
  assertEquals(10, gsab.byteLength);
  function workerCode() {
    function assert(thing) {
      if (!thing) {
        postMessage('error');
      }
    }
    onmessage = function(params) {
      let gsab = params.gsab;
      assert(!(gsab instanceof ResizableArrayBuffer));
      assert(gsab instanceof GrowableSharedArrayBuffer);
      assert(!(gsab instanceof ArrayBuffer));
      assert(!(gsab instanceof SharedArrayBuffer));
      assert(10 == gsab.byteLength);
      gsab.resize(15);
      postMessage('ok');
    }
  }
  let w = new Worker(workerCode, {type: 'function'});
  w.postMessage({gsab: gsab});
  assertEquals('ok', w.getMessage());
  assertEquals(15, gsab.byteLength);
})();

/*(function TestRABResizeBeyondMaxLength() {
  let ab = new ResizableArrayBuffer(10, 20);
  assertEquals(10, ab.byteLength);
  assertThrows(() => { ab.resize(30); });
  assertEquals(10, ab.byteLength);
})();*/

// FIXME: add similar tests for GSAB

// FIXME: tests for the bytelength getter properties

// FIXME: multi-threading & growable; what if a thread wants to grow to 10 and another to 20 and the latter succeeds first - the thread wanting to grow to 10 should... fail?

// FIXME: tests for detached buffers

// FIXME: transmitting array buffer views, typedarrays and rabs.
