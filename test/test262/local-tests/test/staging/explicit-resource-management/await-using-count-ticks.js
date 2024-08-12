// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test if the number of ticks is correct.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

// Block ----------------
asyncTest(async function() {
    let blockValues = [];
    let counter = [];

    (async () => {
        for (let i = 0; i < 10; ++i) {
          counter.push(i);
          await 0;
        }
      })();

    async function TestCPUTicks(){
      await using x = {
        value: 1,
        [Symbol.asyncDispose]() {
          blockValues.push(42);
        }
      };
      await using y = {
        value: 1,
        [Symbol.asyncDispose]() {
          blockValues.push(43);
        }
      };
      blockValues.push(44);
    }
    await TestCPUTicks();
    assert.compareArray(counter, [0, 1, 2, 3]);
    assert.compareArray(blockValues, [44, 43, 42]);
  });
