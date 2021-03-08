// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Checks if we can set a breakpoint on one-line inline functions.');

session.setupScriptMap();
const testFunction = ` function func(a) {console.log(a);}
   console.log("ok");
  func("hi");
  //# sourceURL=testFunction.js`;

Protocol.Debugger.enable().then(onDebuggerEnabled);

async function test() {
  await Protocol.Runtime.evaluate({expression: 'testFunction()'});
  const {result: {locations}} = await Protocol.Debugger.setBreakpointByUrl(
      {lineNumber: 1, url: 'testFunction.js'});
  InspectorTest.logMessage(locations);
  const pauseEvent = Protocol.Debugger.oncePaused();
  Protocol.Runtime.evaluate({expression: 'testFunction()'});
  const {params: {callFrames}} = await pauseEvent;
  InspectorTest.logMessage(callFrames[0]);
  InspectorTest.completeTest();
}

function onDebuggerEnabled() {
  Protocol.Runtime.enable();
  Protocol.Runtime.onExecutionContextCreated(onExecutionContextCreated);
}

async function onExecutionContextCreated(messageObject) {
  const executionContextId = messageObject.params.context.id;
  await testSetBreakpoint(executionContextId, testFunction, 'testFunction.js');
}

async function testSetBreakpoint(executionContextId, func, url) {
  const obj = await Protocol.Runtime.compileScript({
    expression: func,
    sourceURL: url,
    persistScript: true,
    executionContextId: executionContextId
  });
  const scriptId = obj.result.scriptId;
  await Protocol.Runtime.runScript({scriptId});
  const {result} = await Protocol.Debugger.setBreakpointByUrl(
      {lineNumber: 0, url: 'testFunction.js'});
  InspectorTest.logMessage(result);
  // InspectorTest.log("scriptId: " + scriptId);
  // const pauseEvent = Protocol.Debugger.oncePaused();
  // Protocol.Runtime.runScript({scriptId});
  // // InspectorTest.logMessage(msg);
  // const breakResult = await pauseEvent;
  // InspectorTest.logMessage(breakResult.params.callFrames[0]);

  InspectorTest.completeTest();
}
