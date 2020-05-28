// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-sharedarraybuffer --harmony-atomics-waitasync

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

let waiters = 0;

function wait() {
  if (waiters == 0) {
    waitUntilDone();
  }
  ++waiters;
}

function stopwait() {
  --waiters;
  if (waiters == 0) {
    notifyDone();
  }
}

(async function testWokenUpBySameThreadNoTimeout() {
  print("testWokenUpBySameThreadNoTimeout");
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);

  let result = Atomics.waitAsync(i32a, 0, 0);
  assertEquals(true, result.async);
  assertTrue(result.value instanceof Promise);
  assertEquals(1, %AtomicsNumWaitersForTesting(i32a, 0));
  assertEquals(0, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));

/*   let resolved = false;
   result.value.then(
    (value) => { print("resolved"); assertEquals("ok", value); resolved = true; },
    () => { assertUnreachable(); });
*/  let notify_return_value = Atomics.notify(i32a, 0, 1);
  assertEquals(1, notify_return_value);
  assertEquals(0, %AtomicsNumWaitersForTesting(i32a, 0));
  assertEquals(1, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));

  print("going to wait now");
  //assertPromiseResult(result.value, () => { assertEquals("ok", value); resolved = true; }, () => { assertUnreachable(); } );
  
  wait();
  await result.value;
  print("testWokenUpBySameThreadNoTimeout await done");
  stopwait();
  //print("await finished");
  /* setTimeout(()=> {
    assertTrue(resolved);
    assertEquals(0, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));
  }, 0);*/
})();

(async function testPromiseGoesOutOfScope() {
  print("testPromiseGoesOutOfScope");
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);

  let result = Atomics.waitAsync(i32a, 0, 0);
  assertEquals(true, result.async);
  assertTrue(result.value instanceof Promise);
  assertEquals(1, %AtomicsNumWaitersForTesting(i32a, 0));
  assertEquals(0, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));
  
  // FIXME: add a test where we let the Promise go out of scope here and GC it
  // also one where we don't add a then + add a list iteration thing to see we deleted it

  let resolved = false;
  /* result.value.then(
    (value) => { assertEquals("ok", value); resolved = true; },
    () => { assertUnreachable(); });
 */
  // Make the Promise go out of scope.
  // result = null;
  //gc();
  
  let notify_return_value = Atomics.notify(i32a, 0, 1);
  assertEquals(1, notify_return_value);
  assertEquals(0, %AtomicsNumWaitersForTesting(i32a, 0));
  assertEquals(1, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));

  wait();
 await result.value;
 print("testpromisegoes await done");
 stopwait();

/*   setTimeout(()=> {
    assertTrue(resolved);
    assertEquals(0, %AtomicsNumUnresolvedAsyncPromisesForTesting(i32a, 0));
  }, 0);
 */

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