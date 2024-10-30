// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test class auto-accessor decorator functionality.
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

function verifyFirstDecorator(context, name, isStatic, isPrivate) {
  // Context object only has 3 properties for class decorators:
  // kind, name, and addInitializer.
  assert.sameValue(Object.keys(context).length, 6);
  assert.sameValue(context.kind, 'accessor');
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
  function replacementGetter() {
    result.value.replacedGetter = true;
    return replacementGetter.originalGetter.call(this);
  }
  function replacementSetter(val) {
    replacementSetter.originalSetter.call(this, val);
    result.value.replacedSetter = true;
  };
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    assert.sameValue(Object.keys(value).length, 2);
    assert.notSameValue(value.get, undefined);
    assert.notSameValue(value.set, undefined);
    replacementGetter.originalGetter = value.get;
    replacementSetter.originalSetter = value.set;

    result.value = verifyFirstDecorator(context, name, isStatic, isPrivate);
    // The return value of the decorator replaced the method or accessor
    // definition.
    const init = initFactory('init1', 'init1', 'new value1', initialValue);
    return {get: replacementGetter, set: replacementSetter, init};
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    assert.sameValue(value.get, replacementGetter);
    assert.sameValue(value.set, replacementSetter);
    // Test order of execution.
    assert.sameValue(decorator1.executed, true);
    // Test we can add multiple initializers in different decorators.
    context.addInitializer(
        initFactory('extra3', 'extra3', 'ignored', undefined));
    // Test we cannot use the addInitializer function from the first decorator
    // after it finished executing.
    assert.throws(TypeError, () => {result.value.addInitializer(() => {})});
    const init = initFactory('init2', 'init2', 'new value2', 'new value1');
    return {get: undefined, set: undefined, init};
  }

  return [decorator1, decorator2];
}

function decoratorsObjFactory(initialValue, name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  return {decorator1, inner: {decorator2}};
}

function decoratorsFactoryFunctionFactory(
    initialValue, name, isStatic, isPrivate, result) {
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  return (step) => {
    return step === 1 ? decorator1 : decorator2
  };
}

function VerifyPublicAutoAccessorSuccess(testReceiver, decoratorResult, name) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');
  assert.sameValue(testReceiver.init1, 'init1');
  assert.sameValue(testReceiver.init2, 'init2');
  assert.sameValue(testReceiver[name], 'new value2');

  // The decorator access properties for a public method or getter can be used
  // to access properties with the same name in other objects.
  const access = decoratorResult.access;
  assert.sameValue(access.has(testReceiver), true);
  // access.get finds the getter in testReceiver and invokes the replacement
  // getter, which was set by decorator1.
  assert.sameValue(access.get(testReceiver), 'new value2');
  assert.sameValue(decoratorResult.replacedGetter, true);
  // access.set finds the setter in testReceiver and invokes the replacement
  // setter, which was replaced by decorator1.
  assert.sameValue(access.set(testReceiver, 'new value3'), undefined);
  assert.sameValue(decoratorResult.replacedSetter, true);
  assert.sameValue(access.get(testReceiver), 'new value3');

  let obj = {};
  assert.sameValue(access.has(obj), false);
  assert.sameValue(access.get(obj), undefined);
  assert.sameValue(access.set(obj, 42), undefined);
  assert.sameValue(access.get(obj), 42);

  obj = {[name]: 1};
  assert.sameValue(access.has(obj), true);
  assert.sameValue(access.get(obj), 1);
  assert.sameValue(access.set(obj, 42), undefined);
  assert.sameValue(access.get(obj), 42);
}

function VerifyPrivateAutoAccessorSuccess(testReceiver, decoratorResult) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');
  assert.sameValue(testReceiver.init1, 'init1');
  assert.sameValue(testReceiver.init2, 'init2');

  // The decorator access properties for a private field can only be used to
  // access properties in the object that defined them.

  const access = decoratorResult.access;
  assert.sameValue(access.has(testReceiver), true);
  // access.get finds the getter in testReceiver and invokes the replacement
  // getter, which was set by decorator1.
  assert.sameValue(access.get(testReceiver), 'new value2');
  assert.sameValue(decoratorResult.replacedGetter, true);
  // access.set finds the setter in testReceiver and invokes the replacement
  // setter, which was replaced by decorator1.
  assert.sameValue(access.set(testReceiver, 'new value3'), undefined);
  assert.sameValue(decoratorResult.replacedSetter, true);
  assert.sameValue(access.get(testReceiver), 'new value3');

  class D {
    static #x = 42;
  }
  assert.sameValue(access.has(D), false);
  assert.throws(TypeError, () => {access.get(D)});
  assert.throws(TypeError, () => {access.set(D, 'ignored')});

  const proxy = new Proxy(testReceiver, {});
  assert.sameValue(access.has(proxy), false);
  assert.throws(TypeError, () => {access.get(proxy)});
  assert.throws(TypeError, () => {access.set(proxy, 'ignored')});
}

function DecoratorMemberExpressionTestImpl(
    name, propString, isStatic, isPrivate) {
  const result = {value: undefined};
  const initialValue = 42;
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    @decorator2 @decorator1 ${isStatic ? 'static' : ''} accessor ${
      propString} = initialValue;
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    VerifyPrivateAutoAccessorSuccess(testReceiver, result.value);
  } else {
    VerifyPublicAutoAccessorSuccess(testReceiver, result.value, name);
  }
}

function DecoratorMemberExpressionDotAccessTestImpl(
    name, propString, isStatic, isPrivate) {
  const result = {value: undefined};
  const initialValue = 42;
  let obj =
      decoratorsObjFactory(initialValue, name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    @obj.inner.decorator2 @obj.decorator1 ${
      isStatic ? 'static' : ''} accessor ${propString} = initialValue;
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    VerifyPrivateAutoAccessorSuccess(testReceiver, result.value);
  } else {
    VerifyPublicAutoAccessorSuccess(testReceiver, result.value, name);
  }
}

function DecoratorCallExpressionTestImpl(
    name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initialValue = 42;
  let decoratorFactoryFun = decoratorsFactoryFunctionFactory(
      initialValue, name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) ${
      isStatic ? 'static' : ''} accessor ${propString} = initialValue;
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    VerifyPrivateAutoAccessorSuccess(testReceiver, result.value);
  } else {
    VerifyPublicAutoAccessorSuccess(testReceiver, result.value, name);
  }
}

function DecoratorParenthesizedExpressionTestImpl(
    name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initialValue = 42;
  let [decorator1, decorator2] =
      decoratorFactory(initialValue, name, isStatic, isPrivate, result);
  let C;
  eval(`C = class {
    @((() => decorator2)()) @((() => decorator1)()) ${
      isStatic ? 'static' : ''} accessor ${propString} = initialValue;
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    VerifyPrivateAutoAccessorSuccess(testReceiver, result.value);
  } else {
    VerifyPublicAutoAccessorSuccess(testReceiver, result.value, name);
  }
}

function Test(testFunction, isStatic) {
  testFunction('0', `[0]`, isStatic, false);
  testFunction('x', `x`, isStatic, false);
  testFunction('x', `"x"`, isStatic, false);
  testFunction('x', `["x"]`, isStatic, false);
  testFunction('#x', `#x`, isStatic, true);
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
