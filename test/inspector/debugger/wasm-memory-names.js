// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Test wasm memory names');

utils.load('test/mjsunit/wasm/wasm-module-builder.js');

let func;

// No name memory.
function createModuleBytes() {
  let builder = new WasmModuleBuilder();
  builder.addMemory(1, 1);
  func = builder.addFunction('main', kSig_i_i)
             .addBody([kExprI32Const, 0, kExprI32LoadMem, 0, 0])
             .exportAs('main');

  return JSON.stringify(builder.toArray());
}

// Exported memory.
function createModuleBytes1() {
  let builder = new WasmModuleBuilder();
  var memory = builder.addMemory(1, 1);
  builder.addExportOfKind('exported_memory', kExternalMemory);
  func = builder.addFunction('main', kSig_i_i)
             .addBody([kExprI32Const, 0, kExprI32LoadMem, 0, 0])
             .exportAs('main');

  return JSON.stringify(builder.toArray());
}

function createInstance(moduleBytes) {
  let module = new WebAssembly.Module((new Uint8Array(moduleBytes)).buffer);
  instance = new WebAssembly.Instance(module);
}

// Imported memory.
function createModuleBytes2() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory('module_name', 'imported_mem', 0, 1);
  func = builder.addFunction('main', kSig_i_i)
             .addBody([kExprI32Const, 0, kExprI32LoadMem, 0, 0])
             .exportAs('main');

  return JSON.stringify(builder.toArray());
}

function createInstance2(moduleBytes) {
  let module = new WebAssembly.Module((new Uint8Array(moduleBytes)).buffer);
  let memory = new WebAssembly.Memory({initial: 1, maximum: 1});
  instance =
      new WebAssembly.Instance(module, {module_name: {imported_mem: memory}});
}

async function logMemoryName(msg, Protocol) {
  let callFrames = msg.params.callFrames;
  InspectorTest.log('Paused in debugger.');

  let scopeChain = callFrames[0].scopeChain;
  for (let scope of scopeChain) {
    if (scope.type != 'global') continue;

    let globalObjectProps = (await Protocol.Runtime.getProperties({
                              'objectId': scope.object.objectId
                            })).result.result;
    for (let prop of globalObjectProps) {
      InspectorTest.log(`name: ${prop.name}`);
    }
  }
}

async function check() {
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
      {location: {scriptId, lineNumber: 0, columnNumber: func.body_offset}});

  InspectorTest.log('Running main.');
  Protocol.Runtime.evaluate({expression: 'instance.exports.main()'});

  let msg = await Protocol.Debugger.oncePaused();
  await logMemoryName(msg, Protocol);
  await Protocol.Debugger.resume();

  InspectorTest.log('Finished.');
}

(async function test() {
  try {
    Protocol.Debugger.enable();
    Protocol.Runtime.evaluate({
      expression: `
    let instance;`
    });

    // no name memory.
    let moduleBytes = createModuleBytes();
    Protocol.Runtime.evaluate({
      expression: `
      ${createInstance.toString()}
      createInstance(${moduleBytes});`
    });
    await check();

    // export memory.
    let moduleBytes1 = createModuleBytes1();
    Protocol.Runtime.evaluate({
      expression: `
       ${createInstance.toString()}
       createInstance(${moduleBytes1});`
    });
    await check();

    // import memory.
    let moduleBytes2 = createModuleBytes2();
    Protocol.Runtime.evaluate({
      expression: `
       ${createInstance2.toString()}
       createInstance2(${moduleBytes2});`
    });
    await check();

  } catch (exc) {
    InspectorTest.log(`Failed with exception: ${exc}.`);
  } finally {
    InspectorTest.completeTest();
  }
})();
