// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: |
  Test developer exposed AsyncDisposableStack protype methods use() with null.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

asyncTest(async function() {
  let valuesWithNull = [];

  async function TestAsyncDisposableStackUsewithNull() {
    let stack = new AsyncDisposableStack();
    valuesWithNull.push(42);
    stack.use(null);
    stack.use(undefined);
    await stack.disposeAsync();
    valuesWithNull.push(43);
  };

  await TestAsyncDisposableStackUsewithNull();
  assert.compareArray(valuesWithNull, [42, 43]);
});
