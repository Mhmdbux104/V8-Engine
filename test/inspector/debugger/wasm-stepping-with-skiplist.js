// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

utils.load('test/inspector/wasm-inspector-test.js');

let {session, contextGroup, Protocol} =
    InspectorTest.start('Tests stepping through wasm scripts by byte offsets');
session.setupScriptMap();

var builder = new WasmModuleBuilder();

var func_a_idx =
    builder.addFunction('wasm_A', kSig_v_i).addBody([kExprNop, kExprNop]).index;

// wasm_B calls wasm_A <param0> times.
var func_b = builder.addFunction('wasm_B', kSig_v_i)
    .addBody([
      // clang-format off
      kExprLoop, kWasmStmt,               // while
        kExprLocalGet, 0,                 // -
        kExprIf, kWasmStmt,               // if <param0> != 0
          kExprLocalGet, 0,               // -
          kExprI32Const, 1,               // -
          kExprI32Sub,                    // -
          kExprLocalSet, 0,               // decrease <param0>
          ...wasmI32Const(1024),          // some longer i32 const (2 byte imm)
          kExprCallFunction, func_a_idx,  // -
          kExprBr, 1,                     // continue
          kExprEnd,                       // -
        kExprEnd,                         // break
      // clang-format on
    ])
    .exportAs('main');

let fact = builder.addFunction('fact', kSig_i_i)
    .addLocals({i32_count: 1})
    .addBody([
    // clang-format off
    kExprLocalGet, 0,
    kExprIf, kWasmI32,               // if <param0> != 0
      kExprLocalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      kExprCallFunction, 2,
      kExprLocalGet, 0,
      kExprI32Mul,                   //   return fact(<param0> - 1) * <param0>
    kExprElse,                       // else
      kExprI32Const, 1,              //   return 1
    kExprEnd,
    // clang-format on
  ])
  .exportAs('fact');

var module_bytes = builder.toArray();
const loop_start_offset = func_b.body_offset + 16;

runTest()
    .catch(reason => InspectorTest.log(`Failed: ${reason}`))
    .then(InspectorTest.completeTest);

async function runTest() {
  await Protocol.Debugger.enable();
  InspectorTest.log('Setting up global instance variable');
  WasmInspectorTest.instantiate(module_bytes);
  const [, {params: wasmScript}] = await Protocol.Debugger.onceScriptParsed(2);

  InspectorTest.log('Got wasm script: ' + wasmScript.url);

  let bpmsg = await Protocol.Debugger.setBreakpoint({
    location: {
      scriptId: wasmScript.scriptId,
      lineNumber: 0,
      columnNumber: loop_start_offset
    }
  });
  InspectorTest.logMessage(bpmsg.result.actualLocation);

  await checkValidSkipLists(wasmScript.scriptId);
  await checkInvalidSkipLists(wasmScript.scriptId);

  InspectorTest.log('Finished!');
}

async function checkValidSkipLists(scriptId) {
  Protocol.Runtime.evaluate({expression: 'instance.exports.main(5)'});
  const {params: {callFrames}} = await Protocol.Debugger.oncePaused();
  await session.logSourceLocation(callFrames[0].location);

  InspectorTest.log('Test: No skip list');
  let skipList = [];
  await stepThroughOneLoopIteration(skipList);

  InspectorTest.log('Test: Skip lines');
  skipList = [
    createLocationRange(scriptId, 0, 58, 0, 62),
    createLocationRange(scriptId, 0, 66, 0, 71)
  ];
  await stepThroughOneLoopIteration(skipList);

  InspectorTest.log('Test: Start location is inclusive');
  skipList = [
    createLocationRange(scriptId, 0, 59, 0, 62),
  ];
  await stepThroughOneLoopIteration(skipList);

  InspectorTest.log('Test: End location is exclusive');
  skipList = [
    createLocationRange(scriptId, 0, 59, 0, 61),
  ];
  await stepThroughOneLoopIteration(skipList);
  await Protocol.Debugger.resume();
}

async function checkInvalidSkipLists(scriptId) {
  Protocol.Runtime.evaluate({expression: 'instance.exports.main(5)'});
  const {params: {callFrames}} = await Protocol.Debugger.oncePaused();
  await session.logSourceLocation(callFrames[0].location);

  InspectorTest.log('Test: start position has invalid line number');
  let skipList = [
    createLocationRange(scriptId, 0, -1, 0, 61),
  ];
  await stepThroughOneLoopIteration(skipList);

  InspectorTest.log('Test: start position has invalid line number');
  skipList = [
    createLocationRange(scriptId, 0, 70, 0, 61),
  ];
  await stepThroughOneLoopIteration(skipList);

  InspectorTest.log('Test: skip list is not sorted');
  skipList = [
    createLocationRange(scriptId, 0, 50, 0, 61),
    createLocationRange(scriptId, 0, 10, 0, 20)
  ];
  await stepThroughOneLoopIteration(skipList);
}

async function waitForPauseAndStep(stepAction, skipList = []) {
  await waitForPause();
  Protocol.Debugger[stepAction]({skipList});
}

async function stepThroughOneLoopIteration(skipList) {
  InspectorTest.log(
      `Testing step over with skipList: ${JSON.stringify(skipList)}`);
  let topFrameLocation = -1;
  while (topFrameLocation.columnNumber != loop_start_offset) {
    const stepOverMsg = await Protocol.Debugger.stepOver({skipList});
    if (stepOverMsg.error) {
      InspectorTest.log(stepOverMsg.error.message);
      Protocol.Debugger.resume();
      return;
    }
    const {params: {callFrames}} = await Protocol.Debugger.oncePaused();
    topFrameLocation = callFrames[0].location;
    await session.logSourceLocation(topFrameLocation);
  }
}

function createLocationRange(
    scriptId, startLine, startColumn, endLine, endColumn) {
  return {
    scriptId: scriptId,
        start: {lineNumber: startLine, columnNumber: startColumn},
        end: {lineNumber: endLine, columnNumber: endColumn}
  }
}
