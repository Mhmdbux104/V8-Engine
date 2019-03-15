// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start(
    'Checks that inspector does not retain old collected scripts.\n');

(async function main() {
  InspectorTest.log('Limit scripts cache size to 10MB');
  const maxScriptsCacheSize = 10e6;
  Protocol.Debugger.enable({maxScriptsCacheSize});
  const scriptIds = [];
  Protocol.Debugger.onScriptParsed(message => scriptIds.push(message.params.scriptId));

  InspectorTest.log('Generate 5 scripts 1MB each');
  await Protocol.Runtime.evaluate({
      expression: 'for (let i = 0; i < 5; ++i) eval(`"${new Array(5e5).fill("й").join("")}".length`);'});

  const firstPhaseScripts = scriptIds.length;

  InspectorTest.log('Generate 20 more scripts 1MB each');
  await Protocol.Runtime.evaluate({
      expression: 'for (let i = 0; i < 20; ++i) eval(`"${new Array(5e5).fill("й").join("")}".length`);'});

  await Protocol.HeapProfiler.collectGarbage();

  InspectorTest.log('Check that earlier scripts are gone');
  InspectorTest.logMessage(`Total size: ${await sizeOfScripts(scriptIds.slice(0, firstPhaseScripts))}`);

  InspectorTest.log('Check that some of the scripts are still there');
  InspectorTest.logMessage(`Total scripts size > 8.5MB: ${await sizeOfScripts(scriptIds) > 8.5e6}`);

  InspectorTest.completeTest();

  async function sizeOfScripts(scriptIds) {
    let size = 0;
    for (const scriptId of scriptIds) {
      const result = await Protocol.Debugger.getScriptSource({scriptId});
      size += result.result ? result.result.scriptSource.length * 2 : 0;
    }
    return size;
  }
})();
