// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const kNumWorkers = 4;
const kNumBuffers = 4;
const kNumMessages = 9000;
const kAllocInterval = 5;

function AllocBuffer(size = 1000000) {
  let b = new SharedArrayBuffer(size);
  let v = new Int32Array(b);
  return {buffer : b, view : v};
}

function spawnWorkers() {
  let workers = [];
  let script =
      // Each worker allocates a set of local buffers up front.
      // Upon receipt of a message, the worker selects one buffer from
      // its current list of local buffers, post-messages the (old) buffer
      // back to the caller, and replaces that local buffer with the one
      // from the received message.
      // Once in a while, it allocates a new buffer.
`const kNumBuffers = ${kNumBuffers};
  const kAllocInterval = ${kAllocInterval};
  let index = 0;
  let total = 0;
  let buffers = new Array(kNumBuffers);
  for (let i = 0; i < kNumBuffers; i++)
    buffers[i] = AllocBuffer();

  onmessage = function(msg) {
    if (msg.buffer) {
      let old =
          ((total % kAllocInterval) == 0) ? AllocBuffer() : buffers[index];
      buffers[index] = msg.buffer;
      postMessage({buffer : old});
      index = (index + 1) % kNumBuffers;
      total++;
    }
  }
  ` + AllocBuffer.toString();

  //  print("========== Worker script ==========");
  //  print(script);
  //  print("===================================");

  for (let i = 0; i < kNumWorkers; i++) {
    let worker = new Worker(script, {type : 'string'});
    workers.push(worker);
  }
  return workers;
}

(function RunTest() {
  let workers = spawnWorkers();
  let time = performance.now();

  // The main thread repeatedly posts messages to all workers. The response
  // from each worker is a message with a different buffer (perhaps a local
  // one). The main thread posts each received buffer to the next worker in the
  // list, wrapping around. Eventually, buffers will cycle around amongst all
  // the workers, while each retains a local set, keeping some of them alive.
  let buffer = AllocBuffer();
  for (let i = 0; i < kNumMessages; i++) {
    if ((i % 10) == 0) {
      let now = performance.now();
      print(`iteration ${i}, Δ = ${(now - time).toFixed(3)} ms`);
      time = now;
    }

    for (let worker of workers) {
      worker.postMessage({buffer : buffer});
      let msg = worker.getMessage();
      if (msg.buffer)
        buffer = msg.buffer;
    }
  }
})();
