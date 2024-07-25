// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test disposeAsync() on a disposed stack.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

// disposing a disposed stack should not throw --------
asyncTest(async function() {
  let valuesWithTwiceDisposal = [];

  async function TestAsyncDisposableStackUseDisposingTwice() {
    let stack = new AsyncDisposableStack();
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        valuesWithTwiceDisposal.push(42);
      }
    };
    stack.use(disposable);
    await stack.disposeAsync();
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackUseDisposingTwice();
  assert.compareArray(valuesWithTwiceDisposal, [42]);
});
