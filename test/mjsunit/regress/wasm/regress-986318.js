// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let memory = new WebAssembly.Memory({initial : 1, maximum : 1, shared : false});

const kNumWorkers = 10;
const kNumMessages = 100;

function RunWorker() {
  let worker = new Worker(
`onmessage =
   function(msg) {
     if (msg.buffer) postMessage({buffer : msg.buffer});
   }`, {type : 'string'});

  for (let i = 0; i < kNumMessages; i++) {
    worker.postMessage({buffer: memory.buffer});
    let msg = worker.getMessage();
  }
  worker.terminate();
}

(function RunTest() {
  for (let i = 0; i < kNumWorkers; i++) {
    print("Worker " + i);
    RunWorker();
  }
})();
