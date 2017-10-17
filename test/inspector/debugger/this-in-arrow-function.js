// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Checks this in arrow function scope');

(async function test() {
  Protocol.Debugger.enable();
  Protocol.Runtime.evaluate({expression: `
function foo() {
  return () => { let a = this; (() => { debugger; }).call(1); return a; };
}
function boo() {
  foo.call(2)();
}
boo.call(1);`
  });
  let {params:{callFrames:[callFrame1, callFrame2]}} =
      await Protocol.Debugger.oncePaused();
  InspectorTest.log('this in arrow function without usage of this:');
  InspectorTest.logMessage(callFrame1.this);
  InspectorTest.log('this in arrow function with usage of this:');
  InspectorTest.logMessage(callFrame2.this);
  InspectorTest.completeTest();
})();
