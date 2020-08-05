// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

utils.load('test/inspector/wasm-inspector-test.js');

let {session, contextGroup, Protocol} =
    InspectorTest.start('Tests that cloning a module notifies the debugger');

let builder = new WasmModuleBuilder();
builder.addFunction('f', kSig_v_v).addBody([]).exportAs('f');
let moduleBytes = JSON.stringify(builder.toArray());

function serialize(moduleBytes) {
  globalThis.wireBytes = new Uint8Array(moduleBytes);
  let module = new WebAssembly.Module(wireBytes.buffer);
  globalThis.serialized = %SerializeWasmModule(module);
}

function deserializeAndClone() {
  let module =
      %DeserializeWasmModule(globalThis.serialized, globalThis.wireBytes);
  %CloneWasmModule(module);
}

let scriptsSeen = 0;

Protocol.Debugger.onScriptParsed(msg => {
  let url = msg.params.url;
  if (url.startsWith('wasm://')) {
    InspectorTest.log(`Got URL: ${url}`);
    if (++scriptsSeen == 3) {
      InspectorTest.log('Done!');
      InspectorTest.completeTest();
    }
  }
});

(async function test() {
  let evaluate = str => Protocol.Runtime.evaluate({expression: str});
  // Serialize before enabling the debugger, such that we can properly serialize
  // the TurboFan code before tiering down.
  await evaluate(`(${serialize})(${moduleBytes});`);
  await Protocol.Debugger.enable();
  await evaluate(`(${deserializeAndClone})();`);
})();
