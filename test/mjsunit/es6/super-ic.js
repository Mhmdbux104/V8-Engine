// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

(function TestHomeObjectPrototypeNotObject() {
  class A {};

  class B extends A {
    bar() {
      return super.y;
    }
  };

  let o = new B();
  B.prototype = 5;
  assertEquals(undefined, o.bar());
})();

(function testMonomorphicWithGetter() {
  class A {};
  A.prototype.bar = "wrong value: A.prototype.bar";

  class B extends A {
    get bar() {
      return this.test_value;
    }
  };

  class C extends B {};

  class D extends C {
    foo() {
        const b = super.bar;
        return b;
    }
  }
  D.prototype.bar = "wrong value: D.prototype.bar";

  let o = new D();
  o.bar = "wrong value: o.bar";
  o.test_value = "correct value";
  for (let i = 0; i < 1000; ++i) {
    const r = o.foo();
    assertEquals("correct value", r);
  }
})();
