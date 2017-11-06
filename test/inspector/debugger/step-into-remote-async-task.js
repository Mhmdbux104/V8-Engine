// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

InspectorTest.log('Test for step-into remote async task');

let contextGroup1 = new InspectorTest.ContextGroup();
let session1 = contextGroup1.connect();
let Protocol1 = session1.Protocol;
let contextGroup2 = new InspectorTest.ContextGroup();
let session2 = contextGroup2.connect();
let Protocol2 = session2.Protocol;

InspectorTest.runAsyncTestSuite([
  async function testMaster() {
    Protocol1.Debugger.enable();
    Protocol2.Debugger.enable();

    InspectorTest.log('Enable async stacks in both context groups');
    let message = await Protocol1.Debugger.setAsyncCallStackDepth({
      maxDepth: 128
    });
    let asyncTokenSource = message.result.asyncToken;
    message = await Protocol2.Debugger.setAsyncCallStackDepth({
      maxDepth: 128
    });
    let asyncTokenTarget = message.result.asyncToken;

    InspectorTest.log('Break before remote async task scheduled');
    let evaluatePromise = Protocol1.Runtime.evaluate({
      expression: `(function foo() {
        debugger;
        return remoteAsyncTask.scheduled('remote-task', '${asyncTokenTarget}');
      })()
      //# sourceURL=source.js`
    });
    await Protocol1.Debugger.oncePaused();
    Protocol1.Debugger.stepOver();
    await Protocol1.Debugger.oncePaused();
    Protocol1.Debugger.stepInto({breakOnAsyncCall: true});
    let {params:{scheduledAsyncTaskId, scheduledTargetAsyncToken}} =
        await Protocol1.Debugger.oncePaused();
    if (scheduledTargetAsyncToken !== asyncTokenTarget) {
      InspectorTest.log('Target token does not match');
    }

    InspectorTest.log('Call pauseOnAsyncTask on target context group');
    Protocol2.Debugger.pauseOnAsyncTask({
      asyncTaskId: scheduledAsyncTaskId,
      sourceAsyncToken: asyncTokenSource
    });
    Protocol1.Debugger.resume();

    InspectorTest.log('Trigger remote async task on target context group');
    let taskId = (await evaluatePromise).result.result.value;
    Protocol2.Runtime.evaluate({
      expression: `remoteAsyncTask.run(${taskId}, '${asyncTokenSource}',
        function boo() {})
      //# sourceURL=target.js`
    });

    InspectorTest.log('Dump stack trace');
    let {params:{callFrames, remoteAsyncStackTrace}} =
        await Protocol2.Debugger.oncePaused();
    session2.logCallFrames(callFrames);
    let {result:{stackTrace}} = await Protocol1.Debugger.getStackTrace({
      asyncTaskId: remoteAsyncStackTrace.asyncTaskId
    });
    InspectorTest.log(`-- ${stackTrace.description} --`);
    session1.logCallFrames(stackTrace.callFrames);

    InspectorTest.log('\nRestart frame and dump stack trace');
    ({result:{callFrames, remoteAsyncStackTrace}} =
        await Protocol2.Debugger.restartFrame({
          callFrameId: callFrames[0].callFrameId
        }));
    session2.logCallFrames(callFrames);
    ({result:{stackTrace}} = await Protocol1.Debugger.getStackTrace({
      asyncTaskId: remoteAsyncStackTrace.asyncTaskId
    }));
    InspectorTest.log(`-- ${stackTrace.description} --`);
    session1.logCallFrames(stackTrace.callFrames);

    Protocol1.Debugger.setAsyncCallStackDepth({maxDepth: 0});
    Protocol2.Debugger.setAsyncCallStackDepth({maxDepth: 0});
    await Protocol1.Debugger.disable();
    await Protocol2.Debugger.disable();
  },

  async function testAsyncToken() {
    InspectorTest.log('Enable debugger');
    Protocol1.Debugger.enable();
    InspectorTest.log('Set 4 as maxDepth');
    let {result:{asyncToken}} =
        await Protocol1.Debugger.setAsyncCallStackDepth({maxDepth: 4});
    InspectorTest.log(`Async token: ${asyncToken ? '<asyncToken>' : 'none'}`);

    InspectorTest.log('Set 0 as maxDepth');
    ({result:{asyncToken}} = await Protocol1.Debugger.setAsyncCallStackDepth({
      maxDepth: 0
    }));
    InspectorTest.log(`Async token: ${asyncToken ? '<asyncToken>' : 'none'}`);
    await Protocol1.Debugger.disable();
  },

  async function testGetStackTrace() {
    Protocol1.Debugger.enable();
    Protocol1.Debugger.setAsyncCallStackDepth({maxDepth: 4});

    Protocol1.Runtime.enable();
    Protocol1.Runtime.evaluate({
      expression: `function schedule() {
        console.log(remoteAsyncTask.scheduled('remote-task', '*'));
      }
      //# sourceURL=schedule.js`
    })

    InspectorTest.log('Synchronous stack');
    Protocol1.Runtime.evaluate({
      expression: `schedule();//# sourceURL=sync.js`
    });
    let {params:{args:[{value}]}} =
        await Protocol1.Runtime.onceConsoleAPICalled();
    let {result:{stackTrace}} = await Protocol1.Debugger.getStackTrace({
      asyncTaskId: value + ''
    });
    InspectorTest.log('-- ' + stackTrace.description + ' --');
    session1.logCallFrames(stackTrace.callFrames);

    InspectorTest.log('\nsetTimeout stack');
    Protocol1.Runtime.evaluate({
      expression: `setTimeout(schedule, 0);//# sourceURL=sync.js`
    });
    ({params:{args:[{value}]}} =
        await Protocol1.Runtime.onceConsoleAPICalled());
    ({result:{stackTrace}} = await Protocol1.Debugger.getStackTrace({
      asyncTaskId: value + ''
    }));
    InspectorTest.log('-- ' + stackTrace.description + ' --');
    session1.logCallFrames(stackTrace.callFrames);
    InspectorTest.log('-- ' + stackTrace.parent.description + ' --');
    session1.logCallFrames(stackTrace.parent.callFrames);

    InspectorTest.log('\nPromise.then');
    Protocol1.Runtime.evaluate({
      expression: `Promise.resolve().then(schedule);//# sourceURL=sync.js`
    });
    ({params:{args:[{value}]}} =
        await Protocol1.Runtime.onceConsoleAPICalled());
    ({result:{stackTrace}} = await Protocol1.Debugger.getStackTrace({
      asyncTaskId: value + ''
    }));
    InspectorTest.log('-- ' + stackTrace.description + ' --');
    session1.logCallFrames(stackTrace.callFrames);
    InspectorTest.log('-- ' + stackTrace.parent.description + ' --');
    session1.logCallFrames(stackTrace.parent.callFrames);

    Protocol1.Debugger.disable();
    await Protocol2.Debugger.disable();
  }
]);
