// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-sharedarraybuffer --harmony-atomics-waitasync --expose-gc

(function test() {
  let sab = new SharedArrayBuffer(16);
  let i32a = new Int32Array(sab);

  // Create 2 async waiters with timeouts.
  let result1 = Atomics.waitAsync(i32a, 0, 0, 2);
  let result2 = Atomics.waitAsync(i32a, 0, 0, 1);

  assertEquals(true, result1.async);
  assertEquals(true, result2.async);
  assertEquals(2, %AtomicsNumWaitersForTesting(i32a, 0));

  let log = [];
  result1.value.then(
   (value) => { assertEquals("timed-out", value); log.push(1); },
   () => { assertUnreachable(); });
  result2.value.then(
    (value) => { assertEquals("timed-out", value); log.push(2); },
    () => { assertUnreachable(); });

  // Verify that the wakers got woken up in the right order.
  let rounds = 10000;
  function wait() {
    --rounds;
    assertTrue(rounds > 0);
    if (log.length == 2) {
      assertEquals([2, 1], log);
    } else {
      setTimeout(wait, 10);
    }
  }
  setTimeout(wait, 10);
})();
