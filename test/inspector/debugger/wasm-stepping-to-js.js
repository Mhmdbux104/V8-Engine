// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Tests stepping from javascript into wasm');
session.setupScriptMap();

utils.load('test/mjsunit/wasm/wasm-module-builder.js');

let builder = new WasmModuleBuilder();

// wasm_A
builder.addFunction('wasm_A', kSig_v_v)
    .addBody([
      // clang-format off
      kExprNop,   // Line 1
      // clang-format on
    ])
    .exportAs('main');

let module_bytes = builder.toArray();

function instantiate(bytes) {
  let buffer = new ArrayBuffer(bytes.length);
  let view = new Uint8Array(buffer);
  for (let i = 0; i < bytes.length; ++i) {
    view[i] = bytes[i] | 0;
  }

  let module = new WebAssembly.Module(buffer);
  // Set global variable.
  instance = new WebAssembly.Instance(module);
}

let evalWithUrl = (code, url) => Protocol.Runtime.evaluate(
    {'expression': code + '\n//# sourceURL=v8://test/' + url});

Protocol.Debugger.onPaused(async message => {
  InspectorTest.log("paused");
  var frames = message.params.callFrames;
  session.logSourceLocation(frames[0].location);
  let action = step_actions.shift() || 'resume';
  InspectorTest.log('Debugger.' + action)
  await Protocol.Debugger[action]();
})

let step_actions = [
  // start of run 1
  'resume',    // move to breakpoint
  // then get back to Javascript.
  'stepOut',
  'resume',
  // end of run 1

  // start of run 2
  'resume',    // move to breakpoint
  // then get back to Javascript.
  'stepOver',
  'resume',
  // end of run 2

  // start of run 3
  'resume',    // move to breakpoint
  // then get back to Javascript.
  'stepInto',
  'resume',
  // end of run 3
];
let urls = {};

contextGroup.addScript(`
function test() {
  debugger;
  instance.exports.main();
  var x = 1;
  x++;
}
//# sourceURL=test.js`);

(async function Test() {
  await Protocol.Debugger.enable();
  InspectorTest.log('Installing code and global variable.');
  await evalWithUrl('var instance;\n' + instantiate.toString(), 'setup');
  InspectorTest.log('Calling instantiate function.');
  evalWithUrl(
      'instantiate(' + JSON.stringify(module_bytes) + ')', 'callInstantiate');
  const scriptId = await waitForWasmScript();
  InspectorTest.log(
      'Setting breakpoint on line 2, url ' +
      urls[scriptId]);
  let msg = await Protocol.Debugger.setBreakpoint(
      {'location': {'scriptId': scriptId, 'lineNumber': 2}});
  printFailure(msg);
  InspectorTest.logMessage(msg.result.actualLocation);

  InspectorTest.log('Start run 1');
  await Protocol.Runtime.evaluate({ expression: 'test()' });
  InspectorTest.log('exports.main returned!');
  InspectorTest.log('Finished run 1!\n');

  InspectorTest.log('Start run 2');
  await Protocol.Runtime.evaluate({ expression: 'test()' });
  InspectorTest.log('exports.main returned!');
  InspectorTest.log('Finished run 2!\n');

  InspectorTest.log('Start run 3');
  await Protocol.Runtime.evaluate({ expression: 'test()' });
  InspectorTest.log('exports.main returned!');
  InspectorTest.log('Finished run 3!');
  InspectorTest.completeTest();
})();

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
    urls[scriptId] = url;
    InspectorTest.log('Got wasm script: ' + url);
    return scriptId;
  }
}
