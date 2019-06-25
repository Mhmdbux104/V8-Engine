// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {Protocol} = InspectorTest.start(
    'Tests Runtime.evaluate reports exceptions when reportExceptions is true.');

(async function test() {

  Protocol.Runtime.onExceptionThrown(InspectorTest.logMessage);
  await Protocol.Runtime.enable();

  InspectorTest.logMessage('> evaluate without reportExceptions');
  let result = (await Protocol.Runtime.evaluate({
      expression: 'throw "caught exception"',
      returnByValue: true })).result.result;
  InspectorTest.logMessage(`result: ${result.value}`);

  InspectorTest.logMessage('> evaluate without reportExceptions');
  result = (await Protocol.Runtime.evaluate({
      expression: 'throw "reported exception"',
      returnByValue: true,
      reportExceptions: true })).result.result;
  InspectorTest.logMessage(`result: ${result.value}`)

  InspectorTest.logMessage('> evaluate with both reportExceptions and silent');
  const error = (await Protocol.Runtime.evaluate({
      expression: 'throw "exception"',
      returnByValue: true,
      silent: true,
      reportExceptions: true }));
  InspectorTest.logMessage(error);

  InspectorTest.completeTest();
})();
