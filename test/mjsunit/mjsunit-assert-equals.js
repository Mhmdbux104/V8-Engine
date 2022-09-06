// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/* FIXME(mliedtke): Requires clarification.
(function TestAssertEqualsDifferentPrototype() {
  try {
    let a = {};
    let b = Object.create(null);
    assertEquals(a, b);
    throw "unreachable";
  } catch(e) {
    if (e == "unreachable") {
      throw new Error("a and b should not be equal");
    }
  }
})();
*/

(function TestAssertEqualsNonEnumerableProperty() {
  let a = {};
  assertTrue(Reflect.defineProperty(a, "prop", {value: 1}));
  let b = {};
  try {
    assertEquals(a, b);
    throw "unreachable";
  } catch (e) {
    if (e == "unreachable") {
      throw new Error("a and b should not be equal");
    }
  }
})();
