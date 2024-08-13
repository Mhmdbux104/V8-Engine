// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test if the number of microtask ticks is correct.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

asyncTest(async function() {
  let values = [];

  (async () => {
    for (let i = 0; i < 10; ++i) {
      values.push(i);
      await 0;
    }
  })();

  async function TestCountTicks() {
    await using x = {
      value: 1,
      [Symbol.asyncDispose]() {
        values.push(42);
      }
    };
    await using y = {
      value: 1,
      [Symbol.asyncDispose]() {
        values.push(43);
      }
    };
    values.push(44);
  }
  await TestCountTicks();
  assert.compareArray(values, [0, 44, 43, 1, 42, 2, 3]);
});
