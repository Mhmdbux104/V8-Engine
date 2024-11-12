// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test decorator functionality.
features: [decorators]
---*/

function extraInit1() {
  // Receiver is the class constructor
  this.extra = 'extra';
}

function extraInit2() {
  // Receiver is the class constructor
  this.extra2 = 'extra2';
}

function verifyFirstDecorator(value, context) {
  // Class members are already defined.
  assert.sameValue(value.foo(), 0);
  // Context object only has 3 properties for class decorators:
  // kind, name, and addInitializer.
  assert.sameValue(Object.keys(context).length, 3);
  assert.sameValue(context.kind, 'class');
  assert.sameValue(context.name, 'C');
  context.addInitializer(extraInit1);
  context.addInitializer(extraInit2);
  return context.addInitializer;
}

(function TestDecoratorMemberExpression() {
  let addInitializer;
  let initialConstructor;
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    initialConstructor = value;
    addInitializer = verifyFirstDecorator(value, context);
    return value;
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    // Test order of execution.
    assert.sameValue(decorator1.executed, true);
    return value;
  }

  @decorator2
  @decorator1
  class C {
    static foo() {
      return 0
    };
  }

  // addInitializer functions cannot be called after decoration.
  assert.throws(TypeError, () => {eval('addInitializer(extraInit1)')});
  assert.sameValue(initialConstructor, C);
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(C.extra2, 'extra2');
})();

(function TestDecoratorMemberExpressionDotAccess() {
  let addInitializer;
  let initialConstructor;

  const decoratorsObj = {
    decorator1: function(value, context) {
      // Receiver is the function itself.
      this.executed = true;
      initialConstructor = value;
      addInitializer = verifyFirstDecorator(value, context);
      return value;
    },
    innerDecoratorsObj: {
      decorator2: function(value, context) {
        // Test order of execution.
        assert.sameValue(decoratorsObj.decorator1.executed, true);
        return value;
      }
    }
  };

  decoratorsObj.decorator1.executed = false;

  @decoratorsObj
      .innerDecoratorsObj.decorator2 @decoratorsObj.decorator1 class C {
    static foo() {
      return 0
    };
  }

  // addInitializer functions cannot be called after decoration.
  assert.throws(TypeError, () => {eval('addInitializer(extraInit1)')});
  assert.sameValue(initialConstructor, C);
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(C.extra2, 'extra2');
})();

(function TestDecoratorCallExpression() {
  let addInitializer;
  let initialConstructor;
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    initialConstructor = value;
    addInitializer = verifyFirstDecorator(value, context);
    return value;
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    // Test order of execution.
    assert.sameValue(decorator1.executed, true);
    return value;
  }

  function decoratorFactory(step) {
    return step === 1 ? decorator1 : decorator2;
  }

  @decoratorFactory(2)
  @decoratorFactory(1)
  class C {
    static foo() {
      return 0
    };
  }

  // addInitializer functions cannot be called after decoration.
  assert.throws(TypeError, () => {eval('addInitializer(extraInit1)')});
  assert.sameValue(initialConstructor, C);
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(C.extra2, 'extra2');
})();

(function TestDecoratorParenthesizedExpression() {
  let addInitializer;
  let firstDecoratorExecuted = false;
  let initialConstructor;
  @((value, context) => {
    // Test order of execution.
    assert.sameValue(firstDecoratorExecuted, true);
    return value;
  }) @((value, context) => {
    firstDecoratorExecuted = true;
    initialConstructor = value;
    addInitializer = verifyFirstDecorator(value, context);
    return value;
  }) class C {
    static foo() {
      return 0
    };
  }

  // addInitializer functions cannot be called after decoration.
  assert.throws(TypeError, () => {eval('addInitializer(extraInit1)')});
  assert.sameValue(initialConstructor, C);
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(C.extra2, 'extra2');
})();

(function TestDecoratorReturnsClass() {
  class A {}
  class B {}
  function decorator1(value, context) {
    return A;
  }

  function decorator2(value, context) {
    // Second decorator receives the output of the first decorator.
    assert.sameValue(value, A);
    return B;
  }
  @decorator2
  @decorator1
  class C {
    static name() {
      return 'C';
    };
  }
  // The class is replaced by the return value of the second decorator.
  assert.sameValue(C, B);
})();

(function TestDecoratorReturnsFunction() {
  function foo() {}
  function bar() {}

  function decorator1(value, context) {
    return foo;
  }

  function decorator2(value, context) {
    // Second decorator receives the output of the first decorator.
    assert.sameValue(value, foo);
    return bar;
  }
  @decorator2
  @decorator1
  class C {
  }
  assert.sameValue(C, bar);
})();

(function TestDecoratorReturnsProxy() {
  let proxy1 = new Proxy(() => {}, {});
  let proxy2 = new Proxy(() => {}, {});

  function decorator1(value, context) {
    return proxy1;
  }

  function decorator2(value, context) {
    // Second decorator receives the output of the first decorator.
    assert.sameValue(value, proxy1);
    return proxy2;
  }

  @decorator2
  @decorator1
  class C {
  }
  assert.sameValue(C, proxy2);
})();

(function TestDecoratorReturnsUndefined() {
  function decorator1(value, context) {
    return undefined;
  }

  function decorator2(value, context) {
    // The constructor is not updated if the first decorator returns undefined.
    assert.notSameValue(value, undefined);
    return undefined;
  }
  @decorator2
  @decorator1
  class C {
    static foo() {
      return true
    };
  }
  // The class is not replaced by the return value of the second decorator.
  assert.sameValue(C.foo(), true);
})();
