// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-struct --allow-natives-syntax --expose-gc
// Flags: --no-incremental-marking-task

if (this.Worker) {
  (function TestAgentLocalWeakMapCollectionIncrementalMarking() {
    let workerScript = `
      var wm = new WeakMap();
      onmessage = function(msg) {
        if (msg === "gc") {
          let size = %GetWeakCollectionSize(wm);
          gc(); gc();
          postMessage("gced " + size);
        } else {
          (function () { wm.set(msg, msg); })();
          %SimulateIncrementalMarking(true);
          postMessage("set in wm " + %GetWeakCollectionSize(wm));
        }
      };
      postMessage("started");`;

    let worker = new Worker(workerScript, {type: 'string'});
    assertEquals('started', worker.getMessage());

    (function() {
      let T = new SharedStructType(['x']);
      worker.postMessage(new T());
      assertEquals('set in wm 1', worker.getMessage());
    })();

    %SharedGC();
    %SharedGC();

    worker.postMessage('gc');
    assertEquals('gced 0', worker.getMessage());

    worker.terminate();
  })();
}
