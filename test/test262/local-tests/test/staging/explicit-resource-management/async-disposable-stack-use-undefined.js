// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test use() with undefined.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

asyncTest(async function() {
  let valuesWithUndefined = [];

  async function TestAsyncDisposableStackUsewithUndefined() {
    let stack = new AsyncDisposableStack();
    valuesWithUndefined.push(42);
    stack.use(undefined);
    valuesWithUndefined.push(43);
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackUsewithUndefined();
  assert.compareArray(valuesWithUndefined, [42, 43]);
});
