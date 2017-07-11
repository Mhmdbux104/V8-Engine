// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('crbug.com/736302');

(async function main() {
  Protocol.Runtime.enable();
  let r = await Protocol.Runtime.evaluate({expression: `var v3 = {};
  v4 = 16;
  Object.prototype.__defineGetter__(1, function() {
  console.timeStamp(v3);
  v4.toLocaleString();
  })
  var v30 = {};
  v44 = v30[1];`});
  InspectorTest.logMessage(r.result.result.description);
  InspectorTest.completeTest();
})();
