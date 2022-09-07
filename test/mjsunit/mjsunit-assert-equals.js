// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function testAssertNotEquals(a, b) {
  assertNotEquals(a, b);
  try {
    assertEquals(a, b);
    throw "unreachable";
  } catch (e) {
    assertFalse(e == "unreachable");
  }
}

function testAssertEquals(a, b) {
  assertEquals(a, b);
  try {
    assertNotEquals(a, b);
    throw "unreachable";
  } catch (e) {
    assertFalse(e == "unreachable");
  }
}

(function TestAssertEqualsNonEnumerableProperty() {
  let a = {};
  assertTrue(Reflect.defineProperty(a, "prop", {value: 1}));
  testAssertNotEquals({}, a);
  // Both objects are treated as equal if they have the same properties
  // with the same values independent of the property's enumerability.
  testAssertEquals({prop: 1}, a);
  testAssertNotEquals({prop: 2}, a);
})();

(function TestAssertEqualsPropertyOrder() {
  // Test that property order does not matter.
  let a = {};
  a.x = 1;
  a.y = 2;
  let b = {};
  b.y = 2;
  b.x = 1;
  testAssertEquals(a, b);
})();
