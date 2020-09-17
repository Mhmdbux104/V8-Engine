// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Test that builtins appear in profiles.');

function checkError(message) {
  if (!message.error) return;
  InspectorTest.log('Error: ');
  InspectorTest.logMessage(message);
  InspectorTest.completeTest();
}

const builtin_name = 'ArrayConstructorImpl';
const code = 'new Array(10);';

(async function test() {
  Protocol.Profiler.enable();
  checkError(await Protocol.Profiler.start());
  let found_builtin = false;
  let finished_profiles = 0;
  Protocol.Profiler.onConsoleProfileFinished(e => {
    ++finished_profiles;
    let function_names =
        e.params.profile.nodes.map(n => n.callFrame.functionName);
    if (function_names.includes(builtin_name)) found_builtin = true;
  });
  InspectorTest.log(
      `Creating new arrays until ${builtin_name} shows up in the profile...`);
  for (let i = 1; !found_builtin; ++i) {
    checkError(await Protocol.Runtime.evaluate(
        {expression: 'console.profile(\'profile\');'}));
    checkError(await Protocol.Runtime.evaluate(
        {expression: `for (let k = 0; k < ${i}; ++k) { ${code} }`}));
    checkError(await Protocol.Runtime.evaluate(
        {expression: 'console.profileEnd(\'profile\');'}));
    if (finished_profiles != i) {
      InspectorTest.log(
          'Missing consoleProfileFinished message (expected ' + i + ', got ' +
          finished_profiles + ')');
    }
  }
  InspectorTest.log(`Found ${builtin_name} in profile.`);
  InspectorTest.completeTest();
})().catch(e => InspectorTest.log('caught: ' + e));
