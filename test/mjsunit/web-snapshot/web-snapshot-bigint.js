// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-d8-web-snapshot-api --allow-natives-syntax

'use strict';

d8.file.execute('test/mjsunit/web-snapshot/web-snapshot-helpers.js');

(function TestBigInt() {
  function createObjects() {
    const b = 100n;
    const c = 2n ** 222n;
    globalThis.foo = { bar: b, bar1: c };
  }
  const {foo} = takeAndUseWebSnapshot(createObjects, ['foo']);
  assertEquals(100n, foo.bar);
  assertEquals(2n ** 222n , foo.bar1)
})();
