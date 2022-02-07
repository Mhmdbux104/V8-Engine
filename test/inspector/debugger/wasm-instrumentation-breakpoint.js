// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

utils.load('test/inspector/wasm-inspector-test.js');

const {session, contextGroup, Protocol} =
    InspectorTest.start('Test instrumentation breakpoints in wasm.');
session.setupScriptMap();

async function logAndResume(msg) {
  let top_frame = msg.params.callFrames[0];
  let reason = msg.params.reason;
  let hitBreakpoints = msg.params.hitBreakpoints;
  InspectorTest.log(`Paused at ${top_frame.url} with reason "${reason}".`);
  if (!top_frame.url.startsWith('v8://test/')) {
    await session.logSourceLocation(top_frame.location);
  }
  // Report the hit breakpoints to make sure that it is empty, as
  // instrumentation breakpoints should not be reported as normal
  // breakpoints.
  InspectorTest.log(`Hit breakpoints: ${JSON.stringify(hitBreakpoints)}`)
  Protocol.Debugger.resume();
}

// Helper function to run tests to check if we can successfully set and evaluate
// breakpoints on an instrumentation pause.
async function runSetBreakpointOnInstrumentationTest(condition) {
  Protocol.Debugger.onPaused(async msg => {
    const url = msg.params.callFrames[0].url;
    const reason = msg.params.reason;
    InspectorTest.log(reason);
    InspectorTest.log(reason === 'instrumentation');
    InspectorTest.log(url);
    InspectorTest.log(url.startsWith('wasm://'));
    if (reason === 'instrumentation' && url.startsWith('wasm://')) {
      const topCallFrame = msg.params.callFrames[0];
      const scriptId = topCallFrame.location.scriptId;
      const columnNumber = topCallFrame.location.columnNumber;

      InspectorTest.log('Setting breakpoint at instrumentation break location');
      const breakpointInfo = {
        'location': {scriptId, 'lineNumber': 0, columnNumber}
      };
      if (condition) {
        breakpointInfo.condition = condition;
      }

      await Protocol.Debugger.setBreakpoint(breakpointInfo);
    }
    logAndResume(msg);
  });

  const builder = new WasmModuleBuilder();
  const start_fn = builder.addFunction('start', kSig_v_v).addBody([kExprNop]);
  builder.addStart(start_fn.index);

  await Protocol.Runtime.enable();
  await Protocol.Debugger.enable();
  InspectorTest.log('Setting instrumentation breakpoint');
  await Protocol.Debugger.setInstrumentationBreakpoint(
      {instrumentation: 'beforeScriptExecution'});
  InspectorTest.log('Compiling wasm module.');
  await WasmInspectorTest.compile(builder.toArray());
  InspectorTest.log('Instantiating module.');
  await WasmInspectorTest.evalWithUrl(
      'new WebAssembly.Instance(module)', 'instantiate');
  InspectorTest.log('Done.');
  await Protocol.Debugger.disable();
  await Protocol.Runtime.disable();
}

InspectorTest.runAsyncTestSuite([
  async function testBreakInStartFunction() {
    Protocol.Debugger.onPaused(logAndResume);
    const builder = new WasmModuleBuilder();
    const start_fn = builder.addFunction('start', kSig_v_v).addBody([kExprNop]);
    builder.addStart(start_fn.index);

    await Protocol.Runtime.enable();
    await Protocol.Debugger.enable();
    InspectorTest.log('Setting instrumentation breakpoint');
    InspectorTest.logMessage(
        await Protocol.Debugger.setInstrumentationBreakpoint(
            {instrumentation: 'beforeScriptExecution'}));
    InspectorTest.log('Compiling wasm module.');
    await WasmInspectorTest.compile(builder.toArray());
    InspectorTest.log('Instantiating module.');
    await WasmInspectorTest.evalWithUrl(
        'new WebAssembly.Instance(module)', 'instantiate');
    InspectorTest.log(
        'Instantiating a second time (should trigger no breakpoint).');
    await WasmInspectorTest.evalWithUrl(
        'new WebAssembly.Instance(module)', 'instantiate2');
    InspectorTest.log('Done.');
    await Protocol.Debugger.disable();
    await Protocol.Runtime.disable();
  },

  // If we compile twice, we get two instrumentation breakpoints (which might or
  // might not be expected, but it's the current behaviour).
  async function testBreakInStartFunctionCompileTwice() {
    Protocol.Debugger.onPaused(logAndResume);
    const builder = new WasmModuleBuilder();
    const start_fn = builder.addFunction('start', kSig_v_v).addBody([kExprNop]);
    builder.addStart(start_fn.index);

    await Protocol.Runtime.enable();
    await Protocol.Debugger.enable();
    InspectorTest.log('Setting instrumentation breakpoint');
    InspectorTest.logMessage(
        await Protocol.Debugger.setInstrumentationBreakpoint(
            {instrumentation: 'beforeScriptExecution'}));
    InspectorTest.log('Instantiating module.');
    await WasmInspectorTest.instantiate(builder.toArray());
    InspectorTest.log(
        'Instantiating a second time (should trigger another breakpoint).');
    await WasmInspectorTest.instantiate(builder.toArray());
    InspectorTest.log('Done.');
    await Protocol.Debugger.disable();
    await Protocol.Runtime.disable();
  },

  async function testBreakInExportedFunction() {
    Protocol.Debugger.onPaused(logAndResume);
    const builder = new WasmModuleBuilder();
    builder.addFunction('func', kSig_v_v).addBody([kExprNop]).exportFunc();

    await Protocol.Runtime.enable();
    await Protocol.Debugger.enable();
    InspectorTest.log('Setting instrumentation breakpoint');
    InspectorTest.logMessage(
        await Protocol.Debugger.setInstrumentationBreakpoint(
            {instrumentation: 'beforeScriptExecution'}));
    InspectorTest.log('Instantiating wasm module.');
    await WasmInspectorTest.instantiate(builder.toArray());
    InspectorTest.log(
        'Calling exported function \'func\' (should trigger a breakpoint).');
    await WasmInspectorTest.evalWithUrl('instance.exports.func()', 'call_func');
    InspectorTest.log(
        'Calling exported function \'func\' a second time ' +
        '(should trigger no breakpoint).');
    await WasmInspectorTest.evalWithUrl('instance.exports.func()', 'call_func');
    InspectorTest.log('Done.');
    await Protocol.Debugger.disable();
    await Protocol.Runtime.disable();
  },

  async function testBreakOnlyWithSourceMap() {
    const builder = new WasmModuleBuilder();
    builder.addFunction('func', kSig_v_v).addBody([kExprNop]).exportFunc();
    const bytes_no_source_map = builder.toArray();
    builder.addCustomSection('sourceMappingURL', [3, 97, 98, 99]);
    const bytes_with_source_map = builder.toArray();

    await Protocol.Runtime.enable();
    await Protocol.Debugger.enable();
    InspectorTest.log(
        'Setting instrumentation breakpoint for source maps only');
    InspectorTest.logMessage(
        await Protocol.Debugger.setInstrumentationBreakpoint(
            {instrumentation: 'beforeScriptWithSourceMapExecution'}));

    InspectorTest.log('Instantiating wasm module without source map.');
    await WasmInspectorTest.instantiate(bytes_no_source_map);
    InspectorTest.log(
        'Calling exported function \'func\' (should trigger no breakpoint).');
    await WasmInspectorTest.evalWithUrl('instance.exports.func()', 'call_func');

    InspectorTest.log('Instantiating wasm module with source map.');
    await WasmInspectorTest.instantiate(bytes_with_source_map);
    InspectorTest.log(
        'Calling exported function \'func\' (should trigger a breakpoint).');
    await WasmInspectorTest.evalWithUrl('instance.exports.func()', 'call_func');
    InspectorTest.log('Done.');
    await Protocol.Debugger.disable();
    await Protocol.Runtime.disable();
  },

  // Test if we can set a breakpoint on the first breakable location (which is
  // the same location as where the instrumentation breakpoint hits) and
  // successfully hit the breakpoint.
  async function testSetBreakpointOnInstrumentationPause() {
    await runSetBreakpointOnInstrumentationTest('');
  },

  async function
      testSetConditionalBreakpointTrueConditionOnInstrumentationPause() {
        await runSetBreakpointOnInstrumentationTest('3 < 5');
      },

  async function
      testSetConditionalBreakpointFalseConditionOnInstrumentationPause() {
        await runSetBreakpointOnInstrumentationTest('3 > 5');
      },
]);
