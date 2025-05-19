// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Check step into disposall callbacks.');

contextGroup.addInlineScript(
    `
    function f() {
      debugger;
      let a = 1;  // Break 1
      {
        using b = {  // Break 2
          value: 2,
          [Symbol.dispose]() {
            return 42;  // Break 5
          }
        };
        using c = {  // Break 3
          value: 3,
          [Symbol.dispose]() {
            return 43;  // Break 4
          }
        };
      }
      let d = 4;  // Break 6
    };`

);

session.setupScriptMap();
var stepAction;
Protocol.Debugger.onPaused(message => {
  session.logCallFrames(message.params.callFrames);
  InspectorTest.log('');
  Protocol.Debugger[stepAction]();
});
Protocol.Debugger.enable()
InspectorTest.runTestSuite([
  function testStepInto() {
    stepAction = 'stepInto';
    Protocol.Runtime.evaluate({ expression: 'f()' })
      .then(InspectorTest.completeTest)
  }
]);
