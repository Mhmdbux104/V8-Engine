// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
  InspectorTest.start('Checks that console.log is not calling user code');

(async function test(){
  await Protocol.Runtime.enable();
  InspectorTest.logMessage(await Protocol.Runtime.evaluate({expression: `
    var a = [1];
    var calls = 0;
    a.__defineGetter__(0, function() { ++calls; console.log(a); });
    console.log(a);
    calls;
  `}));
  InspectorTest.completeTest();
})();
