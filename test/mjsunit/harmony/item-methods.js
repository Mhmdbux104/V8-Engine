// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-item-methods

'use strict';

[
  [1, 2, 3],
  '123',
  new Uint8Array([1, 2, 3]),
].forEach((v) => {
  assertEquals(v.item(0), v[0]);
  assertEquals(v.item(-1), v[2]);
  assertEquals(v.item(-4), undefined);
  assertEquals(v.item(3), undefined);
  assertEquals(v.item(1337), undefined);
  assertEquals(v.item(-Infinity), undefined);
  assertEquals(v.item(Infinity), undefined);
  assertEquals(v.item(NaN), v[0]);
});

assertThrows(() => {
  Uint8Array.prototype.item.call({});
}, TypeError);
