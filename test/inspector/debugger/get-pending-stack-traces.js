// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Tests Debugger.getPendingStackTraces');

contextGroup.addScript(`
function createPromise(name) {
  eval('\\n' +
  '/* ' + name + '*/\\n' +
  'new Promise(resolve => this[name] = resolve).then(() => 42);');
}

function recursion(i, name) {
  if (i > 0) return Promise.resolve().then(() => recursion(i - 1));
  new Promise(resolve => this[name] = resolve).then(() => 42);
}
`);

session.setupScriptMap();
(async function test() {
  Protocol.Debugger.enable();
  Protocol.Debugger.setAsyncCallStackDepth({maxDepth: 16});
  utils.setCurrentTimeMSForTest(0.0);
  InspectorTest.log('\nCreate two pending promises and dump them..');
  Protocol.Runtime.evaluate(
      {expression: `createPromise('first'), createPromise('second');`});
  await dumpPendingStackTraces(0);
  InspectorTest.log('\nResolve first promise and dump..');
  Protocol.Runtime.evaluate({expression: 'first()'});
  await dumpPendingStackTraces(0);
  InspectorTest.log('\nResolve second promise and dump..');
  Protocol.Runtime.evaluate({expression: 'second()'});
  await dumpPendingStackTraces(0);
  InspectorTest.log('\nCreate third promise..');
  await Protocol.Runtime.evaluate({expression: `createPromise('third');`});
  InspectorTest.log('\nMove time forward and create forth promise..');
  utils.setCurrentTimeMSForTest(100.0);
  await Protocol.Runtime.evaluate({expression: `createPromise('forth');`});
  InspectorTest.log('\nDump with pendingTime = 0:');
  await dumpPendingStackTraces(0);
  InspectorTest.log('\nDump with pendingTime = 50:');
  await dumpPendingStackTraces(50);
  InspectorTest.log('\nDump with pendingTime = 100:');
  await dumpPendingStackTraces(100);
  InspectorTest.log('\nDump with pendingTime = 101:');
  await dumpPendingStackTraces(101);
  InspectorTest.log('\nResolve both promises and dump..')
  Protocol.Runtime.evaluate({expression: 'third(), forth()'});
  await dumpPendingStackTraces(0);
  InspectorTest.log('\nCreate promise with long async chain..')
      await Protocol.Runtime.evaluate(
          {expression: `recursion(5, 'fifth')`, awaitPromise: true});
  {
    const {result: {stackTraces}} =
        await Protocol.Debugger.getPendingStackTraces({pendingTime: 0});
    for (const stackTrace of stackTraces) {
      InspectorTest.log('\nStack trace should contain one stack and parentId:');
      InspectorTest.logMessage(stackTrace);
      InspectorTest.log('\nDump stack trace:');
      let callFrames = stackTrace.callFrames;
      let externalAsyncStackTrace = stackTrace.parentId;
      let asyncStackTrace = null;
      while (true) {
        session.logCallFrames(callFrames);
        if (externalAsyncStackTrace) {
          asyncStackTrace = (await Protocol.Debugger.getStackTrace({
                              stackTraceId: externalAsyncStackTrace
                            })).result.stackTrace;
        }
        if (asyncStackTrace) {
          InspectorTest.log('--' + asyncStackTrace.description + '--');
          callFrames = asyncStackTrace.callFrames;
          externalAsyncStackTrace = asyncStackTrace.parentId;
          asyncStackTrace = asyncStackTrace.parent;
        } else {
          break;
        }
      }
    }
  }
  InspectorTest.completeTest();
})()

async function dumpPendingStackTraces(pendingTime) {
  const {result: {stackTraces}} =
      await Protocol.Debugger.getPendingStackTraces({pendingTime});
  stackTraces.sort(
      (stackA, stackB) =>
          stackA.callFrames[0].scriptId - stackB.callFrames[0].scriptId);
  for (const {callFrames: [topFrame]} of stackTraces) {
    await session.logSourceLocation(topFrame);
  }
}
