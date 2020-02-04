// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(async function() {
  const {session, contextGroup, Protocol} = InspectorTest.start(
      'Checks that threadStateChanged events are emitted for Atomics.wait()');

  await Protocol.Runtime.enable();

  Protocol.Runtime.onThreadStateChanged((msg) => {
    InspectorTest.logMessage(`State changed: ${msg.params.state}`);
  });

  await Protocol.Runtime.evaluate({
    expression: `
    (async () => {
      const sab = new SharedArrayBuffer(1024);
      const array = new Int32Array(sab);
      Atomics.wait(array, 0, 0, 10);
    })();
  `,
    awaitPromise: true
  });

  await Protocol.Runtime.disable();
  InspectorTest.completeTest();
})();
