// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

if (this.Worker) {
  var workerScript =
    `var w = new Worker('postMessage(42)', {type: 'string'});
     onmessage = function(parentMsg) {
       w.postMessage(parentMsg);
       var childMsg = w.getMessage();
       postMessage(childMsg);
     };`;

  var w = new Worker(workerScript, {type: 'string'});
  w.postMessage(9);
  assertEquals(42, w.getMessage());
}
