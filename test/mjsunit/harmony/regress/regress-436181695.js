// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var v = [];

(async () => {
  for (let i = 0; i < 6; ++i) {
    v.push(i);
    await 0;
  }
})();

async function TestCStyleForCountTicks() {
  for (await using x = {value: 42, [Symbol.asyncDispose]() {}}; x.value < 44;
       x.value++) {
    v.push(x.value);
  }
  v.push(44);
}

async function RunTest() {
  await TestCStyleForCountTicks();
  assertSame('0,42,43,1,44,2', v.join(','));
}

RunTest();
