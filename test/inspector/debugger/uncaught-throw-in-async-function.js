// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(async function test() {
  const {session, contextGroup, Protocol} = InspectorTest.start(
      'Test for break on uncaught exception in async function');

  Protocol.Runtime.enable();
  Protocol.Debugger.enable();
  Protocol.Debugger.setPauseOnExceptions({state: 'uncaught'});

  InspectorTest.log('Run async function with uncaught exception..');
  Protocol.Runtime.evaluate({
    expression: `
    async function thrower() {
      await Promise.resolve();
      throw '!';
    }
    (async function() {
      await thrower();
    })();`
  });

  const result = await Promise.race(
      [Protocol.Debugger.oncePaused(), Protocol.Runtime.onceExceptionThrown()]);
  if (result.method !== 'Debugger.paused') {
    InspectorTest.log('FAIL: exception was thrown without break');
  } else {
    InspectorTest.logMessage(result);
  }

  InspectorTest.completeTest();
})()
