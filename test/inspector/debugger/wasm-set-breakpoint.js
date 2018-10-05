// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Tests stepping through wasm scripts.');

utils.load('test/mjsunit/wasm/wasm-constants.js');
utils.load('test/mjsunit/wasm/wasm-module-builder.js');

var builder = new WasmModuleBuilder();

var func_a_idx =
    builder.addFunction('wasm_A', kSig_v_v).addBody([kExprNop, kExprNop]).index;

// wasm_B calls wasm_A <param0> times.
builder.addFunction('wasm_B', kSig_v_i)
    .addBody([
      // clang-format off
      kExprLoop, kWasmStmt,               // while
        kExprGetLocal, 0,                 // -
        kExprIf, kWasmStmt,               // if <param0> != 0
          kExprGetLocal, 0,               // -
          kExprI32Const, 1,               // -
          kExprI32Sub,                    // -
          kExprSetLocal, 0,               // decrease <param0>
          kExprCallFunction, func_a_idx,  // -
          kExprBr, 1,                     // continue
          kExprEnd,                       // -
        kExprEnd,                         // break
      // clang-format on
    ])
    .exportAs('main');

var module_bytes = builder.toArray();

function instantiate(bytes) {
  var buffer = new ArrayBuffer(bytes.length);
  var view = new Uint8Array(buffer);
  for (var i = 0; i < bytes.length; ++i) {
    view[i] = bytes[i] | 0;
  }

  var module = new WebAssembly.Module(buffer);
  return new WebAssembly.Instance(module);
}

const getResult = msg => msg.result || InspectorTest.logMessage(msg);

const evalWithUrl = (code, url) =>
    Protocol.Runtime
        .evaluate({'expression': code + '\n//# sourceURL=v8://test/' + url})
        .then(getResult);

const spawnAsync = func => (func(), Promise.resolve());

function set_b_breakpoint(line) {
  InspectorTest.log(
      'Setting breakpoint on line ' + line + ' on script ' + wasm_B_scriptId);
  return Protocol.Debugger
      .setBreakpoint(
          {'location': {'scriptId': wasm_B_scriptId, 'lineNumber': line}})
      .then(getResult);
}

var wasm_B_scriptId;
var urls = {};
var afterTwoSourcesCallback;

Protocol.Debugger.onPaused((msg) => {
  var loc = msg.params.callFrames[0].location;
  InspectorTest.log('Breaking on line ' + loc.lineNumber);
  Protocol.Debugger.resume();
});
Protocol.Debugger.enable()
    .then(() => InspectorTest.log('Instantiating.'))
    .then(
        () => spawnAsync(
            () => evalWithUrl(
                'var instance = (' + instantiate + ')(' +
                    JSON.stringify(module_bytes) + ');',
                'instantiate')))
    .then(waitForTwoWasmScripts)
    .then(() => set_b_breakpoint(8))
    .then(() => set_b_breakpoint(7))
    .then(() => set_b_breakpoint(6))
    .then(() => set_b_breakpoint(5))
    .then(() => set_b_breakpoint(3))
    .then(() => set_b_breakpoint(4))
    .then(() => InspectorTest.log('Calling main(4)'))
    .then(() => evalWithUrl('instance.exports.main(4)', 'runWasm'))
    .then(() => InspectorTest.log('exports.main returned!'))
    .then(() => InspectorTest.log('Finished!'))
    .then(InspectorTest.completeTest);

async function waitForTwoWasmScripts() {
  var num = 0;
  InspectorTest.log('Waiting for two wasm scripts to be parsed.');
  var src_promises = [];
  while (num < 2) {
    var parsed_msg = await Protocol.Debugger.onceScriptParsed();
    var url = parsed_msg.params.url;
    if (!url.startsWith('wasm://')) {
      InspectorTest.log('Ignoring script with url ' + url);
      continue;
    }
    num += 1;
    var scriptId = parsed_msg.params.scriptId;
    urls[scriptId] = url;
    InspectorTest.log('Got wasm script: ' + url);
    if (url.substr(-2) == '-1') wasm_B_scriptId = scriptId;
    InspectorTest.log('Requesting source for ' + url + '...');
    // Asynchronously request the source.
    src_promises.push(
        [scriptId, Protocol.Debugger.getScriptSource({scriptId: scriptId})]);
  }
  for (src_promise of src_promises) {
    InspectorTest.log('Source of script ' + src_promise[0] + ':');
    var src_msg = await src_promise[1];
    var lines = getResult(src_msg).scriptSource.replace(/\s+$/, '').split('\n');
    InspectorTest.log(
        lines.map((line, nr) => (nr + 1) + ': ' + line).join('\n') + '\n');
  }
}
