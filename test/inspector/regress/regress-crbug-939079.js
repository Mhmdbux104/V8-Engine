// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {Protocol} = InspectorTest.start(
  "Tests that Unicode characters U+FFD0 through U+FFFF are converted correctly.");

Protocol.Runtime.enable();
(async function() {
  for (let code = 0xfdd0; code < 0xffff; code++) {
    await test(code);
  }
  InspectorTest.completeTest();
})();

async function test(code) {
  let result = (await Protocol.Runtime.evaluate({
    expression: `String.fromCharCode(${code})`,
  })).result.result.value.charCodeAt(0);
  if (result !== code) {
    InspectorTest.logMessage(
      `\\u${code.toString(16)} has been converted to \\u${result.toString(16)}`);
  }
}
