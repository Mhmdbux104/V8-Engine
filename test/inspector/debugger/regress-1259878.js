// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const { session, contextGroup, Protocol } = InspectorTest.start(
  'Regression context/scope mismatch');

var testScript = `var C = class{};`;

InspectorTest.runAsyncTestSuite([
  async function test() {
    await Protocol.Runtime.enable();
    await Protocol.Debugger.enable();

    const { result: {scriptId} } = await Protocol.Runtime.compileScript({ expression: testScript, sourceURL: 'test.js', persistScript: true });

    {
      const breakpointId = await Protocol.Debugger.setBreakpointByUrl({url: 'test.js', lineNumber: 0, columnNumber: 0});
      InspectorTest.log(`Breakpoint: ${JSON.stringify(breakpointId)}`)
    }

    const runPromise = Protocol.Runtime.runScript({scriptId});
    {
      const {params: {reason, hitBreakpoints}} = await Protocol.Debugger.oncePaused();
      InspectorTest.log(`paused with reason: ${reason} and breakpoints: ${hitBreakpoints}`);
      await Protocol.Debugger.resume();
    }

    await runPromise;
  }
]);
