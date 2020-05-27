// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-sharedarraybuffer --harmony-atomics-waitasync

load('test/mjsunit/test-async.js');

(function testOutOfBounds() {
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);
  assertThrows(() => {
    Atomics.waitAsync(i32a, 20, 0, 1000);
  }, RangeError);
})();

(function testValueNotEquals() {
    let sab = new SharedArrayBuffer(16);
    let i32a = new Int32Array(sab);

    let result = Atomics.waitAsync(i32a, 0, 1, 1000);
    assertEquals(false, result.async);
    assertEquals("not-equal", result.value);
})();

(function testZeroTimeout() {
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);

  let result = Atomics.waitAsync(i32a, 0, 0, 0);
  assertEquals(false, result.async);
  assertEquals("timed-out", result.value);
})();

(function testWokenUpBySameThreadNoTimeout() {
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);

  let result = Atomics.waitAsync(i32a, 0, 0);
  assertEquals(true, result.async);
  assertTrue(result.value instanceof Promise);

  // FIXME: add a test where we let the Promise go out of scope here and GC it
  // also one where we don't add a then + add a list iteration thing to see we deleted it

  let resolved = false;
  result.value.then(
    (value) => { assertEquals("ok", value); resolved = true; },
    () => { assertTrue(false); });

  let notify_return_value = Atomics.notify(i32a, 0, 1);
  assertEquals(1, notify_return_value);

  setTimeout(()=> { assertTrue(resolved);}, 0);
})();


/*if (this.Worker) {
  print("got worker");

    var TestWaitAsync = function(notify, timeout) {
      let sab = new SharedArrayBuffer(16);
      let i32a = new Int32Array(sab);

      let workerScript =
        `onmessage = function(msg) {
           let i32a = new Int32Array(msg.sab, msg.offset);
           // FIXME: how to pass infinity timeout
           let p = Atomics.waitAsync(i32a, 0, 0, 1000);
           postMessage(result);
         };`;

      var worker = new Worker(workerScript, {type: 'string'});
      worker.postMessage({sab: sab, offset: offset});

      // Spin until the worker is waiting.
      while (%AtomicsNumWaitersForTesting(i32a, 0) != 1) {
          print("spinning, waiting for the worker to wait");
      }

      notify(i32a, 0, 1);
      assertEquals("ok", worker.getMessage());
      worker.terminate();
    };
*/