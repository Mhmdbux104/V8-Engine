// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm

let {session, contextGroup, Protocol} =
    InspectorTest.start('Tests wasm debug-evaluate');

utils.load('test/mjsunit/wasm/wasm-module-builder.js');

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

function printFailure(message) {
  if (!message.result) {
    InspectorTest.logMessage(message);
  }
  return message;
}

let evalWithUrl = (code, url) => Protocol.Runtime.evaluate(
    {'expression': code + '\n//# sourceURL=v8://test/' + url});

async function getWasmScript() {
  while (true) {
    let script = await Protocol.Debugger.onceScriptParsed();
    if (script.params.url.startsWith('wasm://') &&
        script.params.url.split('/').length == 5)
      return script.params;
  }
}

async function handleDebuggerPaused(data, messageObject) {
  let topFrameId = messageObject.params.callFrames[0].callFrameId;
  let params = {callFrame: topFrameId, snippet: data};
  try {
    let evalResult = await Protocol.Debugger.evaluateDebugSnippet(params);
    InspectorTest.log('Result: ' + evalResult.result.result.value);
  } catch (err) {
    InspectorTest.log('Eval failed: ' + err);
    InspectorTest.log('Got: ' + JSON.stringify(evalResult));
  }
  Protocol.Debugger.resume();
}

async function runTest(testName, breakLine, debuggeeBytes, snippetBytes) {
  try {
    await Protocol.Debugger.onPaused(
        handleDebuggerPaused.bind(null, snippetBytes));
    InspectorTest.log('Test: ' + testName);
    const instantiatePromise = evalWithUrl(
        'instantiate(' + JSON.stringify(debuggeeBytes) + ')',
        'callInstantiate');
    let script = await getWasmScript();
    let msg = await Protocol.Debugger.setBreakpoint(
        {'location': {'scriptId': script.scriptId, 'lineNumber': breakLine}});
    printFailure(msg);
    await Protocol.Runtime.evaluate({'expression': 'instance.exports.main()'});
    InspectorTest.log('Finished!');
  } catch (err) {
    InspectorTest.log(err.message);
  }
}

// copied from v8
function encode64(data) {
  var BASE = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
  var PAD = '=';
  var ret = '';
  var leftchar = 0;
  var leftbits = 0;
  for (var i = 0; i < data.length; i++) {
    leftchar = (leftchar << 8) | data[i];
    leftbits += 8;
    while (leftbits >= 6) {
      var curr = (leftchar >> (leftbits - 6)) & 0x3f;
      leftbits -= 6;
      ret += BASE[curr];
    }
  }
  if (leftbits == 2) {
    ret += BASE[(leftchar & 3) << 4];
    ret += PAD + PAD;
  } else if (leftbits == 4) {
    ret += BASE[(leftchar & 0xf) << 2];
    ret += PAD;
  }
  return ret;
}

(async () => {
  try {
    await Protocol.Debugger.enable();
    await evalWithUrl('var instance;\n' + instantiate.toString(), 'setup');

    await (async function TestGetMemory() {
      var debuggee_builder = new WasmModuleBuilder();
      debuggee_builder.addMemory(256, 256);
      debuggee_builder.addFunction('main', kSig_i_v)
          .addBody([
            // clang-format off
      kExprI32Const, 32,
      kExprI32Const, 50,
      kExprI32StoreMem, 0, 0,
      kExprI32Const, 32,
      kExprI32LoadMem, 0, 0,
      kExprReturn
            // clang-format on
          ])
          .exportAs('main');

      var snippet_builder = new WasmModuleBuilder();
      var getMemoryIdx = snippet_builder.addImport(
          '__getMemory', '__getMemory',
          makeSig([kWasmI32, kWasmI32, kWasmI32], []));
      snippet_builder.addImportedMemory('__getMemory', 'memory', 2, 2);
      snippet_builder.addFunction('wasm_format', kSig_v_ii)
          .addBody([
            kExprI32Const, 32, kExprI32Const, 4, kExprLocalGet, 0,
            kExprCallFunction, getMemoryIdx
          ])
          .exportAs('wasm_format');

      await runTest(
          'TestGetMemory', 5, debuggee_builder.toArray(),
          encode64(snippet_builder.toArray()));
    })();

    await (async function TestGeneratedSnippet() {
      const snippet =
          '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';
      var debuggee_builder = new WasmModuleBuilder();
      debuggee_builder.addMemory(256, 256);
      debuggee_builder.addFunction('main', kSig_i_v)
          .addBody([
            // clang-format off
      ...wasmI32Const(1024),
      kExprI32Const, 50,
      kExprI32StoreMem, 0, 0,
      ...wasmI32Const(1024),
      kExprI32LoadMem, 0, 0,
      kExprReturn
            // clang-format on
          ])
          .exportAs('main');
      await runTest(
          'TestGeneratedSnippet', 5, debuggee_builder.toArray(), snippet);
    })();

  } catch (err) {
    InspectorTest.log(err)
  }
  InspectorTest.completeTest();
})();
