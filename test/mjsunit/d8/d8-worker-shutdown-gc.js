// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-gc

const kNumIterations = 256;

function RunOneWorker() {
  let worker = new Worker(
`onmessage =
   function(msg) {
     if (msg.array) {
        msg.array[0] = 99;
        postMessage({array : msg.array});
     }
}`, {type : 'string'});

  let array = new Int32Array([55, -77]);
  worker.postMessage({array : array});
  let msg = worker.getMessage();
  if (msg.array) {
    assertInstanceof(msg.array, Int32Array);
    assertEquals(99, msg.array[0]);
    assertEquals(-77, msg.array[1]);
  }
  worker.terminate();
}

(function RunTest() {
  let time = performance.now();
  for (let i = 0; i < kNumIterations; i++) {
    let now = performance.now();
    print(`iteration ${i}, Δ = ${(now - time).toFixed(3)} ms`);
    RunOneWorker();
    gc();
    time = now;
  }
})();
