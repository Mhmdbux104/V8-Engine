// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

assertEquals(1, Array.prototype.fill.length);

assertArrayEquals([].fill(8), []);
assertArrayEquals([0, 0, 0, 0, 0].fill(), [undefined, undefined, undefined, undefined, undefined]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8), [8, 8, 8, 8, 8]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, 1), [0, 8, 8, 8, 8]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, 10), [0, 0, 0, 0, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, -5), [8, 8, 8, 8, 8]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, 1, 4), [0, 8, 8, 8, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, 1, -1), [0, 8, 8, 8, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, 1, 42), [0, 8, 8, 8, 8]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, -3, 42), [0, 0, 8, 8, 8]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, -3, 4), [0, 0, 8, 8, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, -2, -1), [0, 0, 0, 8, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, -1, -3), [0, 0, 0, 0, 0]);
assertArrayEquals([0, 0, 0, 0, 0].fill(8, undefined, 4), [8, 8, 8, 8, 0]);
assertArrayEquals([ ,  ,  ,  , 0].fill(8, 1, 3), [, 8, 8, , 0]);

// If the range is empty, the array is not actually modified and
// should not throw, even when applied to a frozen object.
assertArrayEquals(Object.freeze([1, 2, 3]).fill(0, 0, 0), [1, 2, 3]);

// Test exceptions
assertThrows('Object.freeze([0]).fill()', TypeError);
assertThrows('Array.prototype.fill.call(null)', TypeError);
assertThrows('Array.prototype.fill.call(undefined)', TypeError);

function TestFillObjectWithAccessors() {
  const kLength = 5;

  let get_log = [];
  let set_log = [];

  let object = {
    length: kLength,
    get 1() {
      get_log.push("get 1");
      return this.foo;
    },

    set 1(val) {
      set_log.push("set 1 " + val);
      this.foo = val;
    }
  };

  Array.prototype.fill.call(object, 42);

  assertArrayEquals([], get_log);
  assertArrayEquals(["set 1 42"], set_log);

  for (let i = 0; i < kLength; ++i) {
    assertEquals(42, object[i]);
  }
}
TestFillObjectWithAccessors();

function TestFillObjectWithMaxNumberLength() {
  let object = {};
  object.length = 2 ** 53 - 1;

  Array.prototype.fill.call(object, 42, 2 ** 53 - 4);

  assertEquals(42, object[2 ** 53 - 4]);
  assertEquals(42, object[2 ** 53 - 3]);
  assertEquals(42, object[2 ** 53 - 2]);
}
TestFillObjectWithMaxNumberLength();

function TestFillObjectWithPrototypeAccessors() {
  let set_log = [];
  let proto = {
    get 1() { return this.foo; },
    set 1(val) { set_log.push("set 1 " + val); this.foo = val }
  };

  let object = { __proto__: proto, 0:0, 2:2, length: 5};

  Array.prototype.fill.call(object, "42");

  assertArrayEquals(["set 1 42"], set_log);
  assertFalse(object.hasOwnProperty(1));
  assertEquals("42", object[1]);
}
TestFillObjectWithPrototypeAccessors();
