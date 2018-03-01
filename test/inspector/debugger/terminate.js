// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

InspectorTest.log('Checks Debugger.terminateExecution');
let contextGroup1 = new InspectorTest.ContextGroup();
let session1 = contextGroup1.connect();
let Protocol1 = session1.Protocol;

session1.setupScriptMap();
Protocol1.Debugger.enable();
InspectorTest.runAsyncTestSuite([
  async function testTerminateExecutionWithoutPause() {
    let msg = await Protocol1.Debugger.terminateExecution();
    InspectorTest.log(msg.error.message);
  },

  async function testTerminateExecutionAfterPause() {
    Protocol1.Debugger.pause();
    Protocol1.Runtime.evaluate({expression: 'while (true);'});
    await waitPauseAndDumpLocation(session1);
    Protocol1.Debugger.terminateExecution();
    await Protocol1.Debugger.onceTerminationCancelled();
  }
]);

async function waitPauseAndDumpLocation(session) {
  var message = await session.Protocol.Debugger.oncePaused();
  InspectorTest.log('paused at:');
  await session.logSourceLocation(message.params.callFrames[0].location);
  return message;
}
