// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Tests that stepOver and stepInto correctly handle skipLists.');

contextGroup.addScript(`function test(input)
{
    debugger;
    var a = 4;
    var sum = 0;
    if (input > 0) {
        sum = a + input;
    }
    var b = 5;
    sum = add(sum, b);
    return sum;
}
//# sourceURL=test.js`);

contextGroup.addScript(`function add(a, b)
  {
    console.log('In function add');
    return a + b;
  }`);

Protocol.Debugger.enable();
runTest()
    .catch(reason => InspectorTest.log(`Failed: ${reason}`))
    .then(InspectorTest.completeTest);

async function runTest() {
  const response = await Protocol.Debugger.onceScriptParsed(2);
  const scriptIds = response.map(msg => msg.params.scriptId);

  await checkValidSkipLists(scriptIds[0], scriptIds[1]);
  await checkInvalidSkipLists(scriptIds[0]);
}

async function checkInvalidSkipLists(scriptId) {
  const actions = ['stepOver', 'stepInto'];
  for (var i in actions) {
    const action = actions[i];
    InspectorTest.log('Test: start position has invalid line number');
    let skipList = [createLocationRange(scriptId, -1, 0, 10, 0)];
    await testStep(skipList, action);

    InspectorTest.log('Test: end position smaller than start position');
    skipList = [createLocationRange(scriptId, 3, 0, 2, 0)];
    await testStep(skipList, action);

    InspectorTest.log('Test: skip list is not sorted');
    skipList = [
      createLocationRange(scriptId, 3, 0, 5, 0),
      createLocationRange(scriptId, 0, 0, 1, 0)
    ];
    await testStep(skipList, action);
  }
}

async function checkValidSkipLists(testScriptId, addScriptId) {
  InspectorTest.log('Test: Stepping over without skip list');
  await testStep([], 'stepOver');

  InspectorTest.log('Test: Stepping over with skip list');
  let skipList = [
    createLocationRange(testScriptId, 5, 0, 7, 5),
    createLocationRange(testScriptId, 9, 0, 9, 19)
  ];
  await testStep(skipList, 'stepOver');

  InspectorTest.log('Test: Stepping over start location is inclusive');
  skipList = [
    createLocationRange(testScriptId, 3, 12, 3, 13),
  ];
  await testStep(skipList, 'stepOver');

  InspectorTest.log('Test: Stepping over end location is exclusive');
  skipList = [
    createLocationRange(testScriptId, 3, 13, 4, 14),
  ];
  await testStep(skipList, 'stepOver');

  InspectorTest.log('Test: Stepping into without skip list');
  skipList = [];
  await testStep(skipList, 'stepInto');

  InspectorTest.log('Test: Stepping into with skip list');
  skipList = [
    createLocationRange(addScriptId, 0, 0, 3, 16),
  ];
  await testStep(skipList, 'stepInto');

  InspectorTest.log('Test: Stepping into start location is inclusive');
  skipList = [
    createLocationRange(addScriptId, 2, 4, 3, 16),
  ];
  await testStep(skipList, 'stepInto');

  InspectorTest.log('Test: Stepping into end location is exclusive');
  skipList = [
    createLocationRange(addScriptId, 2, 4, 3, 17),
  ];
  await testStep(skipList, 'stepInto');
}

async function testStep(skipList, stepAction) {
  InspectorTest.log(
      `Testing ${stepAction} with skipList: ${JSON.stringify(skipList)}`);
  Protocol.Runtime.evaluate({expression: 'test(5);'});
  while (true) {
    const pausedMsg = await Protocol.Debugger.oncePaused();
    const topCallFrame = pausedMsg.params.callFrames[0];
    printCallFrame(topCallFrame);
    if (topCallFrame.location.lineNumber === 10) break;

    const stepOverMsg = await Protocol.Debugger[stepAction]({skipList});
    if (stepOverMsg.error) {
      InspectorTest.log(stepOverMsg.error.message);
      Protocol.Debugger.resume();
      return;
    }
  }
  await Protocol.Debugger.resume();
}

function createLocationRange(
    scriptId, startLine, startColumn, endLine, endColumn) {
  return {
    scriptId: scriptId,
        start: {lineNumber: startLine, columnNumber: startColumn},
        end: {lineNumber: endLine, columnNumber: endColumn}
  }
}

function printCallFrame(frame) {
  InspectorTest.log(
      frame.functionName + ': ' + frame.location.lineNumber + ':' +
      frame.location.columnNumber);
}
