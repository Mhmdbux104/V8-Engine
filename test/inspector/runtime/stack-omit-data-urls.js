// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Checks that we only send along non-data urls.');

Protocol.Runtime.enable();
Protocol.Runtime.onConsoleAPICalled(
    message => InspectorTest.logMessage(message.params));

contextGroup.addScript(`
async function test() {
  console.log("Hello World!");
}
//# sourceURL=test.js`);

(async function test() {
  InspectorTest.log('Test log with datdata uri.');
  const dataUrl = 'data:,pseudoDataUrl';
  await Protocol.Runtime.evaluate({ expression: `test()//# sourceURL=${dataUrl}`});
  InspectorTest.completeTest();
})();
