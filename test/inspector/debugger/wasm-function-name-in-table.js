// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-reftypes

utils.load('test/inspector/wasm-inspector-test.js');

let {session, contextGroup, Protocol} =
    InspectorTest.start('Test wasm function names in tables');

InspectorTest.runAsyncTestSuite([
  async function test() {
    let builder = new WasmModuleBuilder();
    builder.setName('test-module');
    builder.addTable(kWasmAnyFunc, 5).exportAs('exported_table');

    let main = builder.addFunction('main', kSig_i_v)
        .addBody([
          kExprI32Const, 0,
          kExprI32Const, 12,
          kExprI32Add
        ])
        .exportAs('main');
    let f1 = builder.addFunction('my_function_f1', kSig_i_v).addBody([
      kExprI32Const, 1,  // .
    ]);
    let f2 = builder.addFunction('my_function_f2', kSig_i_v).addBody([
      kExprI32Const, 2,  // .
    ]);
    let f3 = builder.addFunction('my_function_f3', kSig_i_v).addBody([
      kExprI32Const, 3,  // .
    ]);
    let f4 = builder.addFunction('my_function_f4', kSig_i_v).addBody([
      kExprI32Const, 4,  // .
    ]);
    builder.addActiveElementSegment(
        0, WasmInitExpr.I32Const(1), [f4.index, f2.index, f1.index, f3.index]);
    let moduleBytes = JSON.stringify(builder.toArray());

    function test(moduleBytes) {
      let module = new WebAssembly.Module((new Uint8Array(moduleBytes)).buffer);
      instance = new WebAssembly.Instance(module);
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
      if (msg.params.url.startsWith('wasm://')) {
        scriptId = msg.params.scriptId;
        break;
      }
    }

    InspectorTest.log('Setting breakpoint in wasm.');
    await Protocol.Debugger.setBreakpoint(
        {location: {scriptId, lineNumber: 0, columnNumber: main.body_offset}});

    InspectorTest.log('Running main.');
    Protocol.Runtime.evaluate({expression: 'instance.exports.main()'});

    let msg = await Protocol.Debugger.oncePaused();
    let callFrames = msg.params.callFrames;
    InspectorTest.log('Paused in debugger.');
    let scopeChain = callFrames[0].scopeChain;
    for (let scope of scopeChain) {
      if (scope.type != 'module') continue;

      let moduleObjectProps = (await Protocol.Runtime.getProperties({
                              'objectId': scope.object.objectId
                            })).result.result;

      for (let prop of moduleObjectProps) {
        if (prop.name != 'tables') continue;
        let subProps = (await Protocol.Runtime.getProperties({
                            objectId: prop.value.objectId
                          })).result.result[0];

        subProps = (await Protocol.Runtime.getProperties({
                            objectId: subProps.value.objectId
                          })).result.internalProperties;

        let entries_object = subProps.filter(p => p.name === '[[Entries]]')[0];

        entries = await Protocol.Runtime.getProperties(
            {objectId: entries_object.value.objectId});

        InspectorTest.log("\nTable entries:");
        for (let entry of entries.result.result) {
          if (entry.value.type ==="object" && entry.value.value === null) {
            InspectorTest.log("  empty");
            continue;
          }
          if (entry.value.type ==="number") {
            InspectorTest.log(`Number of entries: ${entry.value.value}`);
            continue;
          }

          entry = await Protocol.Runtime.getProperties(
            {objectId: entry.value.objectId});

          entry = entry.result.internalProperties;

          let name = entry.filter(p => p.name === '[[Name]]')[0].value.value;
          InspectorTest.log(`  Function name: ${name}`);
        }
      }
    }
  }
]);
