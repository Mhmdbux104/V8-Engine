// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const { session, Protocol, contextGroup } =
  InspectorTest.start('Don\'t crash when stepping over for-of loop header');

session.setupScriptMap();
contextGroup.addScript(`
  function crashMe() {
    for (const e of [1, 2]) {
      () => e;   // Context allocate e.
      debugger;  // step-over from here
    }
  }
`);

Protocol.Debugger.enable();

(async () => {
  let pausedPromise = Protocol.Debugger.oncePaused();
  Protocol.Runtime.evaluate({ expression: 'crashMe()' });
  await pausedPromise;

  pausedPromise = Protocol.Debugger.oncePaused();
  Protocol.Debugger.stepOver();
  let { params: { callFrames } } = await pausedPromise;

  await session.logSourceLocation(callFrames[0].location);

  Protocol.Debugger.resume();

  InspectorTest.completeTest();
})();
