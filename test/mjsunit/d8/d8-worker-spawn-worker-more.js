// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const workerScript =
    `let w = new Worker('postMessage(42)', {type: 'string'});
     onmessage = function(parentMsg) {
       w.postMessage(parentMsg);
       let childMsg = w.getMessage();
       postMessage(childMsg);
     };`;

function RunOne() {
  let w = new Worker(workerScript, {type: 'string'});
  w.postMessage(9);
  assertEquals(42, w.getMessage());
}

if (this.Worker) {
  for (let i = 0; i < 10; i++) {
    RunOne();
  }
}
