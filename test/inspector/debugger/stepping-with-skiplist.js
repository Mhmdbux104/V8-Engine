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
    return a + b;
  }`);

Protocol.Debugger.enable();
runTest()
    .catch(reason => InspectorTest.log(`Failed: ${reason}`))
    .then(InspectorTest.completeTest);

async function runTest() {
  const response = await Protocol.Debugger.onceScriptParsed();
  const scriptId = response.params.scriptId;

  await checkValidSkipLists(scriptId);
  await checkInvalidSkipLists(scriptId);
}

async function checkInvalidSkipLists(scriptId) {
  InspectorTest.log('Test: start position has invalid line number');
  let skipList = [createLocationRange(scriptId, -1, 0, 10, 0)];
  await testStepOver(skipList);

  InspectorTest.log('Test: end position smaller than start position');
  skipList = [createLocationRange(scriptId, 3, 0, 2, 0)];
  await testStepOver(skipList);

  InspectorTest.log('Test: skip list is not sorted');
  skipList = [
    createLocationRange(scriptId, 3, 0, 5, 0),
    createLocationRange(scriptId, 0, 0, 1, 0)
  ];
  await testStepOver(skipList);
}

async function checkValidSkipLists(scriptId) {
  InspectorTest.log('Test: No skip list');
  await testStepOver([]);

  InspectorTest.log('Test: Skip lines');
  let skipList = [
    createLocationRange(scriptId, 5, 0, 7, 5),
    createLocationRange(scriptId, 9, 0, 9, 19)
  ];
  await testStepOver(skipList);

  InspectorTest.log('Test: Start location is inclusive');
  skipList = [
    createLocationRange(scriptId, 3, 12, 3, 13),
  ];
  await testStepOver(skipList);

  InspectorTest.log('Test: End location is exclusive');
  skipList = [
    createLocationRange(scriptId, 3, 13, 4, 14),
  ];
  await testStepOver(skipList);
}

async function testStepOver(skipList) {
  InspectorTest.log(
      `Testing step over with skipList: ${JSON.stringify(skipList)}`);
  Protocol.Runtime.evaluate({expression: 'test(5);'});
  while (true) {
    const pausedMsg = await Protocol.Debugger.oncePaused();
    const topCallFrame = pausedMsg.params.callFrames[0];
    printCallFrame(topCallFrame);
    if (topCallFrame.location.lineNumber === 10) break;

    const stepOverMsg = await Protocol.Debugger.stepOver({skipList});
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
