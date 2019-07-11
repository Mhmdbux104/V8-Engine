// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-threads

const kNumWorkers = 4;
const kNumMemories = 4;
const kNumMessages = 5000;

function AllocMemory(pages = 1, max = pages) {
  let m =
      new WebAssembly.Memory({initial : pages, maximum : max, shared : true});
  return m;
}

function spawnWorkers() {
  let workers = [];
  let script =
      // Each worker allocates a set of local memories up front.
      // Upon receipt of a message, the worker selects one memory from
      // its current list of local memories, post-messages the (old) memory
      // back to the caller, and replaces that local memory with the one
      // from the received message.
`const kNumMemories = ${kNumMemories};
  let index = 0;
  let memories = new Array(kNumMemories);
  for (let i = 0; i < kNumMemories; i++)
    memories[i] = AllocMemory();

  onmessage = function(msg) {
    if (msg.memory) {
      let old = memories[index];
      memories[index] = msg.memory;
      postMessage({memory : old});
      index = (index + 1) % kNumMemories;
    }
  }
  ` + AllocMemory.toString();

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
  let memories = [AllocMemory()];
  let time = performance.now();

  // The main thread repeatedly posts messages to all workers. The response
  // from each worker is a message with a different memory (perhaps a local
  // one). The main thread puts each received memory in a queue that it will
  // eventually send out to all workers. Eventually all workers will have all
  // memories sent to them, and they each retain a small (changing) set of them
  // locally.
  for (let i = 0; i < kNumMessages; i++) {
    if ((i % 10) == 0) {
      let now = performance.now();
      print(`iteration ${i}, Δ = ${(now - time).toFixed(3)} ms`);
      time = now;
    }

    let memory = memories.shift();
    for (let worker of workers) {
      worker.postMessage({memory : memory});
      let msg = worker.getMessage();
      if (msg.memory)
        memories.push(msg.memory);
    }
  }
})();
