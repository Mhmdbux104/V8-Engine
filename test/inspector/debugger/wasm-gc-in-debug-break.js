// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-reftypes --expose-gc
utils.load('test/inspector/wasm-inspector-test.js');

let {session, contextGroup, Protocol} = InspectorTest.start('Tests GC within DebugBreak');
session.setupScriptMap();

let builder = new WasmModuleBuilder();

let f_index = builder.addImport('foo', 'bar', kSig_v_r);

// wasm_A
builder.addFunction('wasm_A', kSig_v_r)
    .addBody([
      // clang-format off
      kExprLocalGet, 0,              // Line 1: get input
      kExprCallFunction, f_index  // -
      // clang-format on
    ])
    .exportAs('main');

let module_bytes = builder.toArray();

let breakCount;

Protocol.Debugger.onPaused(async message => {
  await Protocol.Runtime.evaluate({ expression: 'gc()', includeCommandLineAPI: true});
  breakCount++;
  InspectorTest.log("paused No " + breakCount);
  var frames = message.params.callFrames;
  await session.logSourceLocation(frames[0].location);
  let action = 'resume';
  InspectorTest.log('Debugger.' + action)
  await Protocol.Debugger[action]();
})

let breakpointId;

contextGroup.addScript(`
function test() {
  debug(instance.exports.main);
  instance.exports.main({val: "Hello World"});
}
//# sourceURL=test.js`);

InspectorTest.runAsyncTestSuite([
  async function test() {
    utils.setLogConsoleApiMessageCalls(true);
    breakCount = 0;
    breakpointId = 0;
    await Protocol.Debugger.enable();
    WasmInspectorTest.instantiate(
        module_bytes, 'instance',
        '{foo: {bar: (x) => {console.log(x.val)}}}');
    await waitForWasmScript();
    await Protocol.Runtime.evaluate({ expression: 'test()', includeCommandLineAPI: true});
    InspectorTest.log('exports.main returned!');
  }
]);

function printFailure(message) {
  if (!message.result) {
    InspectorTest.logMessage(message);
  }
  return message;
}

async function waitForWasmScript() {
  InspectorTest.log('Waiting for wasm scripts to be parsed.');
  while (true) {
    let msg = await Protocol.Debugger.onceScriptParsed();
    let url = msg.params.url;
    if (!url.startsWith('wasm://')) {
      InspectorTest.log('Ignoring script with url ' + url);
      continue;
    }
    let scriptId = msg.params.scriptId;
    InspectorTest.log('Got wasm script: ' + url);
    return scriptId;
  }
}
