// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const {session, contextGroup, Protocol} =
    InspectorTest.start('Checks that error stack trace works correctly on disposable and asynDisposable stacks.');

contextGroup.addScript(`
function f() {
  let stack = new DisposableStack();
  const first_disposable = {
    value: 1,
    [Symbol.dispose]() {
      new Error('first);
    }
  };
  const second_disposable = {
    value: 1,
    [Symbol.dispose]() {
      new Error('second);
    }
  };
  stack.use(first_disposable);
  stack.use(second_disposable);
  stack.dispose();
}
`);

InspectorTest.runAsyncTestSuite([
  async function testErrorStackWithRuntimeDisabled() {
    InspectorTest.logMessage(
        await Protocol.Runtime.evaluate({expression: 'f()'}));
  },

  async function testErrorStackWithRuntimeEnabled() {
    await Protocol.Runtime.enable();
    InspectorTest.logMessage(
        await Protocol.Runtime.evaluate({expression: 'f()'}));
    await Protocol.Runtime.disable();
  },
]);
