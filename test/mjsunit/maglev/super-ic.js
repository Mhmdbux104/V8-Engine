// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

class A {
    foo() {
        return 42;
    }
};
class B extends A {
  bar() {
    return super.foo();
  }
};

const o = new B();
%PrepareFunctionForOptimization(o.bar);
assertEquals(o.bar(), 42);
%OptimizeMaglevOnNextCall(o.bar);
assertEquals(o.bar(), 42);
assertTrue(isMaglevved(o.bar));
