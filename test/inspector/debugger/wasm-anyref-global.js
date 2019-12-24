// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-anyref

let {session, contextGroup, Protocol} =
    InspectorTest.start('Test wasm scope information with anyref globals');

(async function() {
  try {
    utils.load('test/mjsunit/wasm/wasm-module-builder.js');

    let builder = new WasmModuleBuilder();
    builder.addImportedGlobal('m', 'global', kWasmAnyRef, false);
    builder.addFunction('func', kSig_v_v)
        .addBody([
          kExprGlobalGet, 0,  //
          kExprDrop,          //
        ])
        .exportAs('main');
    let moduleBytes = JSON.stringify(builder.toArray());

    function test(moduleBytes) {
      let module = new WebAssembly.Module((new Uint8Array(moduleBytes)).buffer);
      let global = 'hello, world';
      instance = new WebAssembly.Instance(module, {m: {global}});
    }

    Protocol.Debugger.enable();
    Protocol.Runtime.evaluate({
      expression: `
      let instance;
      ${test.toString()}
      test(${moduleBytes});`
    });

    InspectorTest.log('Waiting for wasm script to be parsed.');
    let scriptId;
    while (true) {
      let msg = await Protocol.Debugger.onceScriptParsed();
      if (msg.params.url.startsWith('wasm://') &&
        msg.params.url.split('/').length == 5) {
        scriptId = msg.params.scriptId;
        break;
      }
    }

    InspectorTest.log('Setting breakpoint in wasm.');
    await Protocol.Debugger.setBreakpoint(
      { location: { scriptId, lineNumber: 2 } });

    InspectorTest.log('Running main.');
    Protocol.Runtime.evaluate({ expression: 'instance.exports.main()' });

    let msg = await Protocol.Debugger.oncePaused();
    let callFrames = msg.params.callFrames;
    InspectorTest.log('Paused in debugger.');
    let scopeChain = callFrames[0].scopeChain;
    for (let scope of scopeChain) {
      if (scope.type !== 'module') continue;

      const { result: { result: { value } } } =
        await Protocol.Runtime.callFunctionOn({
          objectId: scope.object.objectId,
          functionDeclaration: 'function() { return this; }',
          returnByValue: true
        });
      for (const [propName, propValue] of Object.entries(value)) {
        if (!propName.startsWith('$')) continue;

        InspectorTest.log(`   ${propName}: ${JSON.stringify(propValue)}`);
      }
    }

    InspectorTest.log('Finished.');
  } catch (exc) {
    InspectorTest.log(`Failed with exception: ${exc}.`);
  } finally {
    InspectorTest.completeTest();
  }
})();
