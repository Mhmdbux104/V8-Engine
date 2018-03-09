// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-array-smoosh

assertEquals(Array.prototype.smoosh.length, 0);
assertEquals(Array.prototype.smoosh.name, 'smoosh');

const input = [1, [2], [[3]]];

assertEquals(input.smoosh(0), [1, [2], [[3]]]);
assertEquals(input.smoosh(), [1, 2, [3]]);
assertEquals(input.smoosh(1), [1, 2, [3]]);
assertEquals(input.smoosh(2), [1, 2, 3]);
assertEquals(input.smoosh(Infinity), [1, 2, 3]);

assertThrows(() => {
  input.smoosh(Symbol());
}, TypeError);
assertThrows(() => {
  input.smoosh(Object.create(null));
}, TypeError);
