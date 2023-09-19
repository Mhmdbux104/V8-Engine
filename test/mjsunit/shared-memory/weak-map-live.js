// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-struct --allow-natives-syntax --expose-gc

if (this.Worker) {
  (function TestAgentLocalWeakMap() {
    let workerScript = `
      var wm = new WeakMap();
      var alreadySet = false;
      onmessage = function(msg) {
        if (msg === "gc") {
          gc(); gc();
          postMessage("gced");
        } else if (!alreadySet) {
          (function () { wm.set(msg, msg); })();
          gc(); gc();
          alreadySet = true;
          postMessage("set in wm");
        } else {
          postMessage(wm.get(msg));
        }
      };
      postMessage("started");`;

    let worker = new Worker(workerScript, {type: 'string'});
    assertEquals('started', worker.getMessage());

    let T = new SharedStructType(['x']);
    let key = new T();
    worker.postMessage(key);
    assertEquals('set in wm', worker.getMessage());

    %SharedGC();
    %SharedGC();

    worker.postMessage('gc');
    assertEquals('gced', worker.getMessage());

    worker.postMessage(key);
    assertEquals(key, worker.getMessage());

    worker.terminate();
  })();
}
