// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Tests Debugger.setBreakpointOnFunctionCall infinite loop');

(async function test() {
  Protocol.Debugger.enable();
  {
    const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate(
        {expression: 'function foo() { while (true) {} }; foo'});
    InspectorTest.log('set breakpoint on function call');
    const {result: {breakpointId}} =
        await Protocol.Debugger.setBreakpointOnFunctionCall({objectId});
    InspectorTest.log('call function');
    Protocol.Runtime.evaluate({expression: 'foo()'});
    const {params: {hitBreakpoints}} = await Protocol.Debugger.oncePaused();
    InspectorTest.log('paused');
    InspectorTest.log(
        `hitBreakpoints contains id: ${hitBreakpoints[0] === breakpointId}`);
    await Protocol.Debugger.resume();
    {
      const {params: {hitBreakpoints}} = await Protocol.Debugger.oncePaused();
      InspectorTest.log('paused');
      InspectorTest.log(
          `hitBreakpoints contains id: ${hitBreakpoints[0] === breakpointId}`);
    }
    await Protocol.Debugger.resume({terminateOnResume: true});
    InspectorTest.log('remove breakpoint');
    const result = await Protocol.Debugger.removeBreakpoint({breakpointId});
    InspectorTest.logMessage(result);
    InspectorTest.log('evaluate finished without pause');
  }

  InspectorTest.completeTest();
})();
