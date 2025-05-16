// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --js-explicit-resource-management

const {session, contextGroup, Protocol} = InspectorTest.start(
    'Checks that error stack trace works correctly on disposable and asynDisposable stacks.');

contextGroup.addScript(`
function foo() {
  let stack = new DisposableStack();
  const first_disposable = {
    value: 1,
    [Symbol.dispose]() {
      throw new Error('first');
    }
  };
  const second_disposable = {
    value: 1,
    [Symbol.dispose]() {
      throw new Error('second');
    }
  };
  stack.use(first_disposable);
  stack.use(second_disposable);
  stack.dispose();
}

async function async_foo() {
  let stack = new AsyncDisposableStack();
  const first_disposable = {
    value: 1,
    [Symbol.asyncDispose]() {
      throw new Error('first');
    }
  };
  const second_disposable = {
    value: 1,
    [Symbol.asyncDispose]() {
      throw new Error('second');
    }
  };
  stack.use(first_disposable);
  stack.use(second_disposable);
  await stack.disposeAsync();
}

async function bar() {
  await async_foo();
}
//# sourceURL=test.js
`);

InspectorTest.runAsyncTestSuite([
  async function testErrorStackWithRuntimeDisabled() {
    InspectorTest.logMessage(
        await Protocol.Runtime.evaluate({expression: 'foo()'}));

    await Promise.all([
      Protocol.Runtime.setAsyncCallStackDepth({maxDepth: 5}),
    ]);
    InspectorTest.logMessage(await Protocol.Runtime.evaluate(
        {awaitPromise: true, expression: 'bar()'}));
  },

  async function testErrorStackWithRuntimeEnabled() {
    await Protocol.Runtime.enable();
    InspectorTest.logMessage(
        await Protocol.Runtime.evaluate({expression: 'foo()'}));

    await Promise.all([
      Protocol.Runtime.setAsyncCallStackDepth({maxDepth: 5}),
    ]);
    InspectorTest.logMessage(await Protocol.Runtime.evaluate(
        {awaitPromise: true, expression: 'bar()'}));
    await Protocol.Runtime.disable();
  },
]);
