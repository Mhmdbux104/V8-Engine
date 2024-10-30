// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test class fields decorator functionality.
features: [decorators]
---*/

function initFactory(propertyName) {
  return function() {
    // The receiver is the class intance in the non-static case and the class
    // constructor in the static case.
    this[propertyName] = propertyName;
    // The return value for methods or accessor extra initializers is ignored.
    return 'ignored';
  };
}

function verifyFirstDecorator(context, name, isStatic, isPrivate) {
  // Context object only has 3 properties for class decorators:
  // kind, name, and addInitializer.
  assert.sameValue(Object.keys(context).length, 6);
  assert.sameValue(context.kind, 'setter');
  assert.sameValue(context.name, name);
  assert.sameValue(context.private, isPrivate);
  assert.sameValue(context.static, isStatic);
  // Test we can add multiple initializers in the same decorator.
  context.addInitializer(initFactory('extra1'));
  context.addInitializer(initFactory('extra2'));

  // Methods and getters DecoratorAccessObject only have the `has` and `set`
  // properties.
  let access = context.access;
  assert.sameValue(Object.keys(access).length, 2);
  assert.notSameValue(access.has, undefined);
  assert.notSameValue(access.set, undefined);

  return {addInitializer: context.addInitializer, access: access};
}

function decoratorFactory(name, isStatic, isPrivate, result) {
  function replacementSetter(val) {
    replacementSetter.originalSetter.call(this, val);
    result.value.replaced = true;
  };
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    result.value = verifyFirstDecorator(context, name, isStatic, isPrivate);
    // The return value of the decorator replaced the method or accessor
    // definition.
    replacementSetter.originalSetter = value;
    return replacementSetter;
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    assert.sameValue(value, replacementSetter);
    // Test order of execution.
    assert.sameValue(decorator1.executed, true);
    // Test we can add multiple initializers in different decorators.
    context.addInitializer(
        initFactory('extra3', 'extra3', 'ignored', undefined));
    // Test we cannot use the addInitializer function from the first decorator
    // after it finished executing.
    assert.throws(TypeError, () => {result.value.addInitializer(() => {})});
    return undefined;
  }

  return [decorator1, decorator2];
}

function decoratorsObjFactory(name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(name, isStatic, isPrivate, result);
  decorator1.executed = false;
  return {decorator1, inner: {decorator2}};
}

function decoratorsFactoryFunctionFactory(name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(name, isStatic, isPrivate, result);
  decorator1.executed = false;
  return (step) => {
    return step === 1 ? decorator1 : decorator2
  };
}

function VerifyPublicSetterSuccess(
    testReceiver, decoratorResult, name, testGetter) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');

  // The decorator access properties for a public method or getter can be used
  // to access properties with the same name in other objects.
  const access = decoratorResult.value.access;
  assert.sameValue(access.has(testReceiver), true);
  // access.set finds the setter in testReceiver and invokes the replacement
  // setter, which was replaced by decorator1.
  assert.sameValue(access.set(testReceiver, 'new value'), undefined);
  assert.sameValue(decoratorResult.value.replaced, true);
  assert.sameValue(testGetter(), 'new value');

  let obj = {};
  assert.sameValue(access.has(obj), false);
  assert.sameValue(access.set(obj, 'new value'), undefined);
  assert.sameValue(obj[name], 'new value');

  obj = {[name]: 1};
  assert.sameValue(access.has(obj), true);
  assert.sameValue(access.set(obj, 'new value'), undefined);
  assert.sameValue(obj[name], 'new value');
}

function VerifyPrivateSetterSuccess(testReceiver, decoratorResult, testGetter) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');

  // The decorator access properties for a private field can only be used to
  // access properties in the object that defined them.

  const access = decoratorResult.value.access;
  assert.sameValue(access.has(testReceiver), true);
  // access.set finds the setter in testReceiver and invokes the replacement
  // setter, which was replaced by decorator1.
  assert.sameValue(access.set(testReceiver, 'new value'), undefined);
  assert.sameValue(decoratorResult.value.replaced, true);
  assert.sameValue(testGetter(), 'new value');

  class D {
    static #x = 42;
  }
  assert.sameValue(access.has(D), false);
  assert.throws(TypeError, () => {access.set(D, 'new value')});

  const proxy = new Proxy(testReceiver, {});
  assert.sameValue(access.has(proxy), false);
  assert.throws(TypeError, () => {access.set(proxy, 'new value')});
}

function DecoratorMemberExpressionTestImpl(
    name, propertySymbol, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalValue = 42;
  let [decorator1, decorator2] =
      decoratorFactory(name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    ${isStatic ? 'static' : ''} #privateValue = ${initalValue};
    @decorator2 @decorator1 ${isStatic ? 'static' : ''} set ${
      propertySymbol}(val){this.#privateValue = val;};
    ${isStatic ? 'static' : ''} testGetter(){return this.#privateValue;}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  let testGetter = () => (testReceiver.testGetter.call(testReceiver));
  if (isPrivate) {
    VerifyPrivateSetterSuccess(testReceiver, result, testGetter);
  } else {
    VerifyPublicSetterSuccess(testReceiver, result, name, testGetter);
  }
}

function DecoratorMemberExpressionDotAccessTestImpl(
    name, propertySymbol, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalValue = 42;
  let obj = decoratorsObjFactory(name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    ${isStatic ? 'static' : ''} #privateValue = ${initalValue};
    @obj.inner.decorator2 @obj.decorator1 ${isStatic ? 'static' : ''} set ${
      propertySymbol}(val){this.#privateValue = val;};
    ${isStatic ? 'static' : ''} testGetter(){return this.#privateValue;}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  let testGetter = () => (testReceiver.testGetter.call(testReceiver));
  if (isPrivate) {
    VerifyPrivateSetterSuccess(testReceiver, result, testGetter);
  } else {
    VerifyPublicSetterSuccess(testReceiver, result, name, testGetter);
  }
}

function DecoratorCallExpressionTestImpl(
    name, propertySymbol, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalValue = 42;
  let decoratorFactoryFun =
      decoratorsFactoryFunctionFactory(name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    ${isStatic ? 'static' : ''} #privateValue = ${initalValue};
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) ${
      isStatic ? 'static' :
                 ''} set ${propertySymbol}(val){this.#privateValue = val;};
    ${isStatic ? 'static' : ''} testGetter(){return this.#privateValue;}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  let testGetter = () => (testReceiver.testGetter.call(testReceiver));
  if (isPrivate) {
    VerifyPrivateSetterSuccess(testReceiver, result, testGetter);
  } else {
    VerifyPublicSetterSuccess(testReceiver, result, name, testGetter);
  }
}

function DecoratorParenthesizedExpressionTestImpl(
    name, propertySymbol, isStatic, isPrivate) {
  const result = {value: undefined};
  const initalValue = 42;
  let [decorator1, decorator2] =
      decoratorFactory(name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    ${isStatic ? 'static' : ''} #privateValue = ${initalValue};
    @((() => decorator2)()) @((() => decorator1)()) ${
      isStatic ? 'static' :
                 ''} set ${propertySymbol}(val){this.#privateValue = val;};
    ${isStatic ? 'static' : ''} testGetter(){return this.#privateValue;}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  let testGetter = () => (testReceiver.testGetter.call(testReceiver));
  if (isPrivate) {
    VerifyPrivateSetterSuccess(testReceiver, result, testGetter);
  } else {
    VerifyPublicSetterSuccess(testReceiver, result, name, testGetter);
  }
}

function Test(testFunction, isStatic) {
  testFunction('0', '[0]', isStatic, false);
  testFunction('x', 'x', isStatic, false);
  testFunction('x', '"x"', isStatic, false);
  testFunction('x', '["x"]', isStatic, false);
  testFunction('#x', '#x', isStatic, true);
}

(function TestDecoratorMemberExpression() {
  Test(DecoratorMemberExpressionTestImpl, /*isStatic=*/ false);
  Test(DecoratorMemberExpressionTestImpl, /*isStatic=*/ true);
})();

(function TestDecoratorMemberExpressionDotAccess() {
  Test(DecoratorMemberExpressionDotAccessTestImpl, /*isStatic=*/ false);
  Test(DecoratorMemberExpressionDotAccessTestImpl, /*isStatic=*/ true);
})();

(function TestDecoratorCallExpressionDotAccess() {
  Test(DecoratorCallExpressionTestImpl, /*isStatic=*/ false);
  Test(DecoratorCallExpressionTestImpl, /*isStatic=*/ true);
})();

(function TestDecoratorParenthesizedExpressionDotAccess() {
  Test(DecoratorParenthesizedExpressionTestImpl, /*isStatic=*/ false);
  Test(DecoratorParenthesizedExpressionTestImpl, /*isStatic=*/ true);
})();
