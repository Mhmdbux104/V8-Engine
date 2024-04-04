// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const {session, contextGroup, Protocol} =
    InspectorTest.start('Checks retrieving large scripts is somewhat performant');

// InspectorTest.startDumpingProtocolMessages();

const script = '(function test() {' + '\n'.repeat(1024 * 1024 * 10) + 'return 42;})(); debugger;';

(async () => {
  const scripts = new Map();
  Protocol.Debugger.onScriptParsed(({ params: { scriptId, url } }) => {
    scripts.set(url, scriptId);
  });

  await Protocol.Debugger.enable();

  // contextGroup.addScript(script, 0, 0, 'big.js');

  Protocol.Runtime.evaluate({
    expression: "new Function(`// foo\n`.repeat(1024 * 1024 * 10) + `return 42\n//# sourceURL=big.js`); debugger;",
  });
  await Protocol.Debugger.oncePaused();

  const { result: { scriptSource } } = await Protocol.Debugger.getScriptSource({ scriptId: scripts.get('big.js') });
  InspectorTest.log(`Received script source of length ${scriptSource.length}`);
  await Protocol.Debugger.resume();
  InspectorTest.completeTest();
})();
