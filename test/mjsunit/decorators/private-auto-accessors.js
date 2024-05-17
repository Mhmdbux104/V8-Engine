// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --js-decorators

(function TestUninitializedPrivateAccessor() {
  class C {
    accessor #x;
    assertFieldIsUndefined() {
      assertEquals(undefined, this.#x);
    }
    assertFieldMatchesValue(value) {
      assertEquals(value, this.#x);
    }
    setField(value) {
      this.#x = value;
    }
  }
  let c = new C();
  c.assertFieldIsUndefined();
  c.setField(42);
  c.assertFieldMatchesValue(42);
})();

(function TestInitializedPrivateAccessor() {
  class C {
    accessor #x = 5;
    assertFieldMatchesValue(value) {
      assertEquals(value, this.#x);
    }
    setField(value) {
      this.#x = value;
    }
  }
  let c = new C();
  c.assertFieldMatchesValue(5);
  c.setField(42);
  c.assertFieldMatchesValue(42);
})();

(function TestInitializedMultiplePrivateAccessor() {
  class C {
    accessor #x = 5;
    accessor #y = 42;
    assertFieldsMatcheValues(value_x, value_y) {
      assertEquals(value_x, this.#x);
      assertEquals(value_y, this.#y);
    }
  }
  let c = new C();
  c.assertFieldsMatcheValues(5, 42);
})();

(function TestThrowOnDuplicatedName() {
  // Auto-accessors will instantiate private getter and setter with the same
  // name, which shouldn't collide with other private variables.
  assertEarlyError('class C { accessor #x = 5; accessor #x = 42; }');
  assertEarlyError('class C { accessor #x = 5; #x = 42; }');
  assertEarlyError('class C { accessor #x = 5; get #x() {}; }');
  assertEarlyError('class C { accessor #x = 5; set #x(value) {}; }');
  assertEarlyError('class C { accessor #x = 5; #x() {}; }');
  assertEarlyError('class C { accessor #x = 5; static #x = 42; }');
  assertEarlyError('class C { static accessor #x = 5; #x = 42; }');
  assertEarlyError('class C { static accessor #x = 5; static #x = 42; }');
})();

(function TestUninitializedStaticPrivateAccessor() {
  class C {
    static #x;
    static assertFieldIsUndefined() {
      assertEquals(undefined, C.#x);
    }
    static assertFieldMatchesValue(value) {
      assertEquals(value, C.#x);
    }
    static setField(value) {
      C.#x = value;
    }
  }
  C.assertFieldIsUndefined();
  C.setField(42);
  C.assertFieldMatchesValue(42);
})();

(function TestInitializedStaticPrivateAccessor() {
  class C {
    static accessor #x = 5;
    static assertFieldMatchesValue(value) {
      assertEquals(value, C.#x);
    }
    static setField(value) {
      C.#x = value;
    }
  }
  C.assertFieldMatchesValue(5);
  C.setField(42);
  C.assertFieldMatchesValue(42);
})();
