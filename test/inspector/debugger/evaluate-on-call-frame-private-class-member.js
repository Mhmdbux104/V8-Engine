// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const {session, contextGroup, Protocol} =
  InspectorTest.start(`Evaluate private class member out of class scope`);

(async () => {
  await Protocol.Debugger.enable();
  contextGroup.addScript(`
  class A {
    #name = "old";
    constructor() {
      debugger;
    }
  }
  const a = new A();
  `, 0, 0, 'test.js');

  Protocol.Debugger.enable();
  Protocol.Runtime.evaluate({expression: 'run()'});

  const {params: {callFrames}} = await Protocol.Debugger.oncePaused();
  const frame = callFrames[0];

  let { result: { result } } =
    await Protocol.Debugger.evaluateOnCallFrame({
      callFrameId: frame.callFrameId,
      expression: 'this.#name'
  });
  InspectorTest.logMessage(result);

  ({ result: { result } } =
    await Protocol.Debugger.evaluateOnCallFrame({
      callFrameId: frame.callFrameId,
      expression: 'this.#name = "new"'
  }));
  InspectorTest.logMessage(result);

  ({ result: { result } } =
    await Protocol.Debugger.evaluateOnCallFrame({
      callFrameId: frame.callFrameId,
      expression: 'this.#name'
  }));
  InspectorTest.logMessage(result);
  InspectorTest.completeTest();
})();
