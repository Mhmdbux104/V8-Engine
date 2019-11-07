// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start('Tests stepping from javascript into wasm');
session.setupScriptMap();

utils.load('test/mjsunit/wasm/wasm-module-builder.js');

let builder = new WasmModuleBuilder();

let func_a_idx =
    builder.addFunction('wasm_A', kSig_v_v).addBody([kExprNop, kExprNop]).index;

// wasm_B calls wasm_A <param0> times.
builder.addFunction('wasm_B', kSig_v_i)
    .addBody([
      // clang-format off
      kExprLoop, kWasmStmt,               // while
        kExprLocalGet, 0,                 // -
        kExprIf, kWasmStmt,               // if <param0> != 0
          kExprLocalGet, 0,               // -
          kExprI32Const, 1,               // -
          kExprI32Sub,                    // -
          kExprLocalSet, 0,               // decrease <param0>
          kExprCallFunction, func_a_idx,  // -
          kExprBr, 1,                     // continue
          kExprEnd,                       // -
        kExprEnd,                         // break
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

let wasm_B_scriptId;
let step_actions = [
  'stepInto',  // # debugger
  'stepInto',  // step into instance.exports.main(1)
  'resume',    // move to breakpoint
  'stepInto',  // == stepOver, to call instruction
  'stepInto',  // into call to wasm_A
  'stepOver',  // over first nop
  'stepOut',   // out of wasm_A
  // then just resume.
  'resume'
];
let sources = {};
let urls = {};
let afterTwoSourcesCallback;

function logPauseLocation(message) {
  session.logCallFrames(message.params.callFrames);
  return session.logSourceLocation(message.params.callFrames[0].location);
}

contextGroup.addScript(`
function test() {
  debugger;
  instance.exports.main(1);
}
//# sourceURL=test.js`);

(async function Test() {
  await Protocol.Debugger.enable();
  InspectorTest.log('Installing code an global variable.');
  await evalWithUrl('var instance;\n' + instantiate.toString(), 'setup');
  InspectorTest.log('Calling instantiate function.');
  evalWithUrl(
      'instantiate(' + JSON.stringify(module_bytes) + ')', 'callInstantiate');
  await waitForTwoWasmScripts();
  InspectorTest.log(
      'Setting breakpoint on line 7 (on the setlocal before the call), url ' +
      urls[wasm_B_scriptId]);
  let msg = await Protocol.Debugger.setBreakpoint(
      {'location': {'scriptId': wasm_B_scriptId, 'lineNumber': 7}});
  printFailure(msg);
  InspectorTest.logMessage(msg.result.actualLocation);
  await Protocol.Runtime.evaluate({ expression: 'test()' });
  InspectorTest.log('exports.main returned!');
  InspectorTest.log('Finished!');
  InspectorTest.completeTest();
})();

function printFailure(message) {
  if (!message.result) {
    InspectorTest.logMessage(message);
  }
  return message;
}

async function waitForTwoWasmScripts() {
  let num = 0;
  InspectorTest.log('Waiting for two wasm scripts to be parsed.');
  let source_promises = [];
  async function getWasmSource(scriptId) {
    let msg = await Protocol.Debugger.getScriptSource({scriptId: scriptId});
    printFailure(msg);
    InspectorTest.log(msg.result.scriptSource);
    sources[scriptId] = msg.result.scriptSource;
  }
  while (num < 2) {
    let msg = await Protocol.Debugger.onceScriptParsed();
    let url = msg.params.url;
    if (!url.startsWith('wasm://')) {
      InspectorTest.log('Ignoring script with url ' + url);
      continue;
    }
    num += 1;
    let scriptId = msg.params.scriptId;
    urls[scriptId] = url;
    InspectorTest.log('Got wasm script: ' + url);
    if (url.substr(-2) == '-1') wasm_B_scriptId = scriptId;
    InspectorTest.log('Requesting source for ' + url + '...');
    source_promises.push(getWasmSource(scriptId));
  }
  await Promise.all(source_promises);
}
