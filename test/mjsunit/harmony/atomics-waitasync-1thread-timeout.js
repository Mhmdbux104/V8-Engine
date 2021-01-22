// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-sharedarraybuffer --harmony-atomics-waitasync

// For better fuzzability, this function is duplicated (instead of having a
// separate helper script).
function runTestWithWorker(worker_code, expected_messages) {
  const w = new Worker(worker_code);
  w.postMessage('start');
  let i = 0;
  while (i < expected_messages.length) {
    const m = w.getMessage();
    assertEquals(expected_messages[i], m);
    ++i;
  }
  w.terminate();
}

function workerCode() {
  onmessage = function() {
    const sab = new SharedArrayBuffer(16);
    const i32a = new Int32Array(sab);

    // Create a waiter with a timeout.
    const result = Atomics.waitAsync(i32a, 0, 0, 1);

    result.value.then(
      (value) => { postMessage("result " + value); },
      () => { postMessage("unexpected"); });
  };
}

const expected_messages = [
  "result timed-out"
];

runTestWithWorker(workerCode, expected_messages);
