// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test decorator functionality.
features: [decorators]
---*/

(function TestClassDecoratorsReturnSameValue() {
  let addInitializer;

  function extraInit1() {
    // Receiver is the class constructor
    this.extra = 'extra';
  }

  function extraInit2() {
    // Receiver is the class constructor
    this.extra2 = 'extra2';
  }

  function decorator1(value, context) {
    // Receiver is the function itself.
    this.decorator1Executed = true;
    // Class members are already defined.
    assert.sameValue(value.foo(), 0);
    assert.sameValue(context.kind, 'class');
    assert.sameValue(context.name, 'C');
    context.addInitializer(extraInit1);
    context.addInitializer(extraInit2);
    addInitializer = context.addInitializer;
    return value;
  }
  decorator1.decorator1Executed = false;

  function decorator2(value, context) {
    assert.sameValue(decorator1.decorator1Executed, true);
    return value;
  }

  @decorator2 @decorator1 class C{
    static foo() {return 0};
  }

  assert.throws(TypeError, () => {eval('addInitializer(extraInit1)')});
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(C.extra2, 'extra2');
})();
