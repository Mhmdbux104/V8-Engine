// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Checks if we keep alive breakpoint information for top-level functions.');

session.setupScriptMap();
var executionContextId;

const callGarbageCollector = `
  %CollectGarbage("");
  %CollectGarbage("");
  %CollectGarbage("");
  %CollectGarbage("");
`;

const topLevelFunction = `console.log('This is a top level function')`
const moduleFunction =
    `function testFunc() { console.log('This is a module function') }`

Protocol.Debugger.enable().then(onDebuggerEnabled);

function onDebuggerEnabled() {
  Protocol.Runtime.enable();
  Protocol.Runtime.onExecutionContextCreated(onExecutionContextCreated);
}

function onExecutionContextCreated(messageObject) {
  executionContextId = messageObject.params.context.id;
  testSetBreakpoint(executionContextId, topLevelFunction, 'topLevel.js')
  testSetBreakpoint(executionContextId, moduleFunction, 'moduleFunc.js')
}

function testSetBreakpoint(executionContextId, func, url) {
  Protocol.Runtime
      .compileScript({
        expression: func,
        sourceURL: url,
        persistScript: true,
        executionContextId: executionContextId
      })
      .then(x => onCompileScript(x, url));
}

function onCompileScript(obj, url) {
  scriptId = obj.result.scriptId;
  Protocol.Runtime.runScript({scriptId})
      .then(
          () => Protocol.Runtime.evaluate(
              {expression: `${callGarbageCollector}`}))
      .then(() => Protocol.Debugger.setBreakpointByUrl({lineNumber: 0, url}))
      .then(result => {
        InspectorTest.log(`Result of setting breakpoint in ${url}`);
        InspectorTest.log(JSON.stringify(result));
        InspectorTest.completeTest();
      });
}
