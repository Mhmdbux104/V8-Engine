// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test class fields decorator functionality.
features: [decorators]
---*/

function initFactory(
    propertyName, propertyValue, returnValue, expectedInitialValue) {
  return function(initialValue) {
    // For extra initializers initialValue should be undefined.
    assert.sameValue(initialValue, expectedInitialValue);
    this[propertyName] = propertyValue;
    return returnValue;
  };
}

function verifyFirstDecorator(value, context, name, isStatic, isPrivate) {
  // Context object only has 3 properties for class decorators:
  // kind, name, and addInitializer.
  assert.sameValue(Object.keys(context).length, 6);
  assert.sameValue(context.kind, 'field');
  assert.sameValue(context.name, name);
  assert.sameValue(context.private, isPrivate);
  assert.sameValue(context.static, isStatic);
  // Test we can add multiple initializers in the same decorator.
  context.addInitializer(initFactory('extra1', 'extra1', 'ignored', undefined));
  context.addInitializer(initFactory('extra2', 'extra2', 'ignored', undefined));

  let access = context.access;
  assert.sameValue(Object.keys(access).length, 3);
  assert.notSameValue(access.get, undefined);
  assert.notSameValue(access.set, undefined);
  assert.notSameValue(access.has, undefined);

  return {addInitializer: context.addInitializer, access: access};
}

function decoratorFactory(initialValue, name, isStatic, isPrivate, result) {
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    assert.sameValue(value, undefined);
    result.value =
        verifyFirstDecorator(value, context, name, isStatic, isPrivate);
    return initFactory('init1', 'init1', 'new value1', initialValue);
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    // Test order of execution.
    assert.sameValue(decorator1.executed, true);
    // Test we can add multiple initializers in different decorators.
    context.addInitializer(
        initFactory('extra3', 'extra3', 'ignored', undefined));
    // Test we cannot use the addInitializer function from the first decorator
    // after it finished executing.
    assert.throws(TypeError, () => {result.value.addInitializer(() => {})});
    return initFactory('init2', 'init2', 'new value2', 'new value1');
  }

  return [decorator1, decorator2];
}

function decoratorsObjFactory(initialValue, name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  decorator1.executed = false;
  return {decorator1, inner: {decorator2}};
}

function decoratorsFactoryFunctionFactory(
    initialValue, name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  decorator1.executed = false;
  return (step) => {
    return step === 1 ? decorator1 : decorator2
  };
}

function VerifyPublicFieldSuccess(c, decoratorResult) {
  assert.sameValue(c.extra1, 'extra1');
  assert.sameValue(c.extra2, 'extra2');
  assert.sameValue(c.extra3, 'extra3');
  assert.sameValue(c.init1, 'init1');
  assert.sameValue(c.init2, 'init2');
  assert.sameValue(c.x, 'new value2');

  // The decorator access properties for a public field can be used to access
  // properties with the same name in other objects.

  const access = decoratorResult.access;
  assert.sameValue(access.has(c), true);
  assert.sameValue(access.get(c), 'new value2');
  assert.sameValue(access.set(c, 'new value3'), undefined);
  assert.sameValue(access.get(c), 'new value3');

  let obj = {};
  assert.sameValue(access.has(obj), false);
  assert.sameValue(access.get(obj), undefined);
  assert.sameValue(access.set(obj, 42), undefined);
  assert.sameValue(access.get(obj), 42);

  obj = {x: 1};
  assert.sameValue(access.has(obj), true);
  assert.sameValue(access.get(obj), 1);
  assert.sameValue(access.set(obj, 42), undefined);
  assert.sameValue(access.get(obj), 42);
}

function VerifyPrivateFieldSuccess(c, decoratorResult) {
  assert.sameValue(c.extra1, 'extra1');
  assert.sameValue(c.extra2, 'extra2');
  assert.sameValue(c.extra3, 'extra3');
  assert.sameValue(c.init1, 'init1');
  assert.sameValue(c.init2, 'init2');

  // The decorator access properties for a private field can only be used to
  // access properties in the object that defined them.

  const access = decoratorResult.access;
  assert.sameValue(access.has(c), true);
  assert.sameValue(access.get(c), 'new value2');
  assert.sameValue(access.set(c, 'new value3'), undefined);
  assert.sameValue(access.get(c), 'new value3');

  class D {
    static #x = 42;
  }
  // assert.throws(TypeError, () => {access.has(D)});
  assert.throws(TypeError, () => {access.get(D)});
  assert.throws(TypeError, () => {access.set(D, 'new value3')});
}

(function TestDecoratorMemberExpressionInstance() {
  const initialValue = 0;
  const result = {value: undefined};
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);

  class C1 {
    @decorator2 @decorator1 x = initialValue;
  }
  let c = new C1();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);
  class C2 {
    @decorator2 @decorator1 'x' = initialValue;
  }
  c = new C2();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);
  class C3 {
    @decorator2 @decorator1['x'] = initialValue;
  }
  c = new C3();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, '#x', false, true, result);
  class C4 {
    @decorator2 @decorator1 #x = initialValue;
  }
  c = new C4();
  VerifyPrivateFieldSuccess(c, result.value);
})();

(function TestDecoratorMemberExpressionDotAccessInstance() {
  let decorator1Result;
  const initialValue = 0;
  const result = {value: undefined};

  let obj = decoratorsObjFactory(initialValue, 'x', false, false, result);
  class C1 {
    @obj.inner.decorator2 @obj.decorator1 x = initialValue;
  }
  let c = new C1();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, 'x', false, false, result);
  class C2 {
    @obj.inner.decorator2 @obj.decorator1 'x' = initialValue;
  }
  c = new C2();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, 'x', false, false, result);
  class C3 {
    @obj.inner.decorator2 @obj.decorator1['x'] = initialValue;
  }
  c = new C3();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, '#x', false, true, result);
  class C4 {
    @obj.inner.decorator2 @obj.decorator1 #x = initialValue;
  }
  c = new C4();
  VerifyPrivateFieldSuccess(c, result.value);
})();

(function TestDecoratorCallExpressionInstace() {
  let decorator1Result;
  const initialValue = 0;
  const result = {value: undefined};
  let decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', false, false, result);
  class C1 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) x = initialValue;
  }
  let c = new C1();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', false, false, result);
  class C2 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) 'x' = initialValue;
  }
  c = new C2();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', false, false, result);
  class C3 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1)['x'] = initialValue;
  }
  c = new C3();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, '#x', false, true, result);
  class C4 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) #x = initialValue;
  }
  c = new C4();
  VerifyPrivateFieldSuccess(c, result.value);
})();

(function TestDecoratorParenthesizedExpressionInstance() {
  const initialValue = 0;
  const result = {value: undefined};
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);

  class C1 {
    @((() => decorator2)()) @((() => decorator1)()) x = initialValue;
  }
  let c = new C1();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);
  class C2 {
    @((() => decorator2)()) @((() => decorator1)()) 'x' = initialValue;
  }
  c = new C2();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', false, false, result);
  class C3 {
    @((() => decorator2)()) @((() => decorator1)())['x'] = initialValue;
  }
  c = new C3();
  VerifyPublicFieldSuccess(c, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, '#x', false, true, result);
  class C4 {
    @((() => decorator2)()) @((() => decorator1)()) #x = initialValue;
  }
  c = new C4();
  VerifyPrivateFieldSuccess(c, result.value);
})();

(function TestDecoratorMemberExpressionStatic() {
  const initialValue = 0;
  const result = {value: undefined};
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);

  class C1 {
    @decorator2 @decorator1 static x = initialValue;
  }
  VerifyPublicFieldSuccess(C1, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);
  class C2 {
    @decorator2 @decorator1 static 'x' = initialValue;
  }
  VerifyPublicFieldSuccess(C2, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);
  class C3 {
    @decorator2 @decorator1 static['x'] = initialValue;
  }
  VerifyPublicFieldSuccess(C3, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, '#x', true, true, result);
  class C4 {
    @decorator2 @decorator1 static #x = initialValue;
  }
  VerifyPrivateFieldSuccess(C4, result.value);
})();

(function TestDecoratorMemberExpressionDotAccessStatic() {
  let decorator1Result;
  const initialValue = 0;
  const result = {value: undefined};

  let obj = decoratorsObjFactory(initialValue, 'x', true, false, result);
  class C1 {
    @obj.inner.decorator2 @obj.decorator1 static x = initialValue;
  }
  VerifyPublicFieldSuccess(C1, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, 'x', true, false, result);
  class C2 {
    @obj.inner.decorator2 @obj.decorator1 static 'x' = initialValue;
  }
  VerifyPublicFieldSuccess(C2, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, 'x', true, false, result);
  class C3 {
    @obj.inner.decorator2 @obj.decorator1 static['x'] = initialValue;
  }
  VerifyPublicFieldSuccess(C3, result.value);

  result.value = undefined;
  obj = decoratorsObjFactory(initialValue, '#x', true, true, result);
  class C4 {
    @obj.inner.decorator2 @obj.decorator1 static #x = initialValue;
  }
  VerifyPrivateFieldSuccess(C4, result.value);
})();

(function TestDecoratorCallExpressionStatic() {
  let decorator1Result;
  const initialValue = 0;
  const result = {value: undefined};
  let decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', true, false, result);
  class C1 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) static x = initialValue;
  }
  VerifyPublicFieldSuccess(C1, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', true, false, result);
  class C2 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) static 'x' = initialValue;
  }
  VerifyPublicFieldSuccess(C2, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, 'x', true, false, result);
  class C3 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) static['x'] = initialValue;
  }
  VerifyPublicFieldSuccess(C3, result.value);

  result.value = undefined;
  decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(initialValue, '#x', true, true, result);
  class C4 {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) static #x = initialValue;
  }
  VerifyPrivateFieldSuccess(C4, result.value);
})();

(function TestDecoratorParenthesizedExpressionStatic() {
  const initialValue = 0;
  const result = {value: undefined};
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);

  class C1 {
    @((() => decorator2)()) @((() => decorator1)()) static x = initialValue;
  }
  VerifyPublicFieldSuccess(C1, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);
  class C2 {
    @((() => decorator2)()) @((() => decorator1)()) static 'x' = initialValue;
  }
  VerifyPublicFieldSuccess(C2, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, 'x', true, false, result);
  class C3 {
    @((() => decorator2)()) @((() => decorator1)()) static['x'] = initialValue;
  }
  VerifyPublicFieldSuccess(C3, result.value);

  result.value = undefined;
  [decorator1, decorator2] =
      decoratorFactory(initialValue, '#x', true, true, result);
  class C4 {
    @((() => decorator2)()) @((() => decorator1)()) static #x = initialValue;
  }
  VerifyPrivateFieldSuccess(C4, result.value);
})();
