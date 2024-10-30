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

function verifyFirstDecorator(kind, context, name, isStatic, isPrivate) {
  // Context object only has 3 properties for class decorators:
  // kind, name, and addInitializer.
  assert.sameValue(Object.keys(context).length, 6);
  assert.sameValue(context.kind, kind);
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
  assert.notSameValue(access.get, undefined);

  return {addInitializer: context.addInitializer, access: access};
}

function decoratorFactory(
    kind, name, isStatic, isPrivate, result, expectedInitialValue,
    expectedDecoratr2Value) {
  const replacementMethod = () => 'replaced';
  function decorator1(value, context) {
    // Receiver is the function itself.
    this.executed = true;
    assert.sameValue(value(), expectedInitialValue);
    result.value =
        verifyFirstDecorator(kind, context, name, isStatic, isPrivate);
    // The return value of the decorator replaced the method or accessor
    // definition.
    return replacementMethod;
  }
  decorator1.executed = false;

  function decorator2(value, context) {
    assert.sameValue(value, replacementMethod);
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

function decoratorsObjFactory(
    kind, name, isStatic, isPrivate, result, expectedInitialValue) {
  let [decorator1, decorator2] = decoratorFactory(
      kind, name, isStatic, isPrivate, result, expectedInitialValue);
  decorator1.executed = false;
  return {decorator1, inner: {decorator2}};
}

function decoratorsFactoryFunctionFactory(
    kind, name, isStatic, isPrivate, result, expectedInitialValue) {
  let [decorator1, decorator2] = decoratorFactory(
      kind, name, isStatic, isPrivate, result, expectedInitialValue);
  decorator1.executed = false;
  return (step) => {
    return step === 1 ? decorator1 : decorator2
  };
}

function VerifyPublicMethodOrGetterSuccess(
    testReceiver, decoratorResult, name) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');

  // The decorator access properties for a public method or getter can be used
  // to access properties with the same name in other objects.
  const access = decoratorResult.access;
  assert.sameValue(access.has(testReceiver), true);
  assert.sameValue(access.get(testReceiver), testReceiver[name]);

  let obj = {};
  assert.sameValue(access.has(obj), false);
  assert.sameValue(access.get(obj), undefined);

  obj = {[name]: 1};
  assert.sameValue(access.has(obj), true);
  assert.sameValue(access.get(obj), 1);
}

function VerifyPrivateMethodOrGetterSuccess(
    testReceiver, decoratorResult, expectedGetResult) {
  assert.sameValue(testReceiver.extra1, 'extra1');
  assert.sameValue(testReceiver.extra2, 'extra2');
  assert.sameValue(testReceiver.extra3, 'extra3');

  // The decorator access properties for a private field can only be used to
  // access properties in the object that defined them.

  const access = decoratorResult.access;
  assert.sameValue(access.has(testReceiver), true);
  assert.sameValue(access.get(testReceiver), expectedGetResult);

  class D {
    static #x = 42;
  }
  assert.sameValue(access.has(D), false);
  assert.throws(TypeError, () => {access.get(D)});

  const proxy = new Proxy(testReceiver, {});
  assert.sameValue(access.has(proxy), false);
  assert.throws(TypeError, () => {access.get(proxy)});
}

function DecoratorMemberExpressionTestImpl(
    kind, name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalReturnValue = 42;
  let [decorator1, decorator2] = decoratorFactory(
      kind, name, isStatic, isPrivate, result, initalReturnValue);
  let C;
  eval(`C = class {
    @decorator2 @decorator1 ${isStatic ? 'static' : ''} ${
      propString}(){return initalReturnValue;};
    ${
      isPrivate ? `${isStatic ? 'static' : ''} getX(){return this.${name};}` :
                  ''}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    let expectedGetResult = testReceiver.getX();
    VerifyPrivateMethodOrGetterSuccess(
        testReceiver, result.value, expectedGetResult);
  } else {
    VerifyPublicMethodOrGetterSuccess(testReceiver, result.value, name);
  }
}

function DecoratorMemberExpressionDotAccessTestImpl(
    kind, name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalReturnValue = 42;
  let obj = decoratorsObjFactory(
      kind, name, isStatic, isPrivate, result, initalReturnValue);
  let C;
  eval(`C = class {
    @obj.inner.decorator2 @obj.decorator1 ${isStatic ? 'static' : ''} ${
      propString}(){return initalReturnValue;};
    ${
      isPrivate ? `${isStatic ? 'static' : ''} getX(){return this.${name};}` :
                  ''}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    let expectedGetResult = testReceiver.getX();
    VerifyPrivateMethodOrGetterSuccess(
        testReceiver, result.value, expectedGetResult);
  } else {
    VerifyPublicMethodOrGetterSuccess(testReceiver, result.value, name);
  }
}

function DecoratorCallExpressionTestImpl(
    kind, name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalReturnValue = 42;
  let decoratorFactoryFun = decoratorsFactoryFunctionFactory(
      kind, name, isStatic, isPrivate, result, initalReturnValue);
  let C;
  eval(`C = class {
    @decoratorFactoryFun(2) @decoratorFactoryFun(1) ${
      isStatic ? 'static' : ''} ${propString}(){return initalReturnValue;};
    ${
      isPrivate ? `${isStatic ? 'static' : ''} getX(){return this.${name};}` :
                  ''}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    let expectedGetResult = testReceiver.getX();
    VerifyPrivateMethodOrGetterSuccess(
        testReceiver, result.value, expectedGetResult);
  } else {
    VerifyPublicMethodOrGetterSuccess(testReceiver, result.value, name);
  }
}

function DecoratorParenthesizedExpressionTestImpl(
    kind, name, propString, isStatic, isPrivate = false) {
  const result = {value: undefined};
  const initalReturnValue = 42;
  let [decorator1, decorator2] = decoratorFactory(
      kind, name, isStatic, isPrivate, result, initalReturnValue);
  let C;
  eval(`C = class {
    @((() => decorator2)()) @((() => decorator1)()) ${
      isStatic ? 'static' : ''} ${propString}(){return initalReturnValue;};
    ${
      isPrivate ? `${isStatic ? 'static' : ''} getX(){return this.${name};}` :
                  ''}
  }`);
  let testReceiver;
  if (isStatic) {
    testReceiver = C;
  } else {
    testReceiver = new C();
  }
  if (isPrivate) {
    let expectedGetResult = testReceiver.getX();
    VerifyPrivateMethodOrGetterSuccess(
        testReceiver, result.value, expectedGetResult);
  } else {
    VerifyPublicMethodOrGetterSuccess(testReceiver, result.value, name);
  }
}

function Test(testFunction, kind, isStatic) {
  const prefix = kind === 'getter' ? 'get ' : '';
  testFunction(kind, '0', `${prefix}[0]`, isStatic, false);
  testFunction(kind, 'x', `${prefix}x`, isStatic, false);
  testFunction(kind, 'x', `${prefix}"x"`, isStatic, false);
  testFunction(kind, 'x', `${prefix}["x"]`, isStatic, false);
  testFunction(kind, '#x', `${prefix}#x`, isStatic, true);
}

(function TestDecoratorMemberExpression() {
  Test(DecoratorMemberExpressionTestImpl, 'method', /*isStatic=*/ false);
  Test(DecoratorMemberExpressionTestImpl, 'getter', /*isStatic=*/ false);
  Test(DecoratorMemberExpressionTestImpl, 'method', /*isStatic=*/ true);
  Test(DecoratorMemberExpressionTestImpl, 'getter', /*isStatic=*/ true);
})();

(function TestDecoratorMemberExpressionDotAccess() {
  Test(
      DecoratorMemberExpressionDotAccessTestImpl, 'method',
      /*isStatic=*/ false);
  Test(
      DecoratorMemberExpressionDotAccessTestImpl, 'getter',
      /*isStatic=*/ false);
  Test(
      DecoratorMemberExpressionDotAccessTestImpl, 'method', /*isStatic=*/ true);
  Test(
      DecoratorMemberExpressionDotAccessTestImpl, 'getter', /*isStatic=*/ true);
})();

(function TestDecoratorCallExpressionDotAccess() {
  Test(DecoratorCallExpressionTestImpl, 'method', /*isStatic=*/ false);
  Test(DecoratorCallExpressionTestImpl, 'getter', /*isStatic=*/ false);
  Test(DecoratorCallExpressionTestImpl, 'method', /*isStatic=*/ true);
  Test(DecoratorCallExpressionTestImpl, 'getter', /*isStatic=*/ true);
})();

(function TestDecoratorParenthesizedExpressionDotAccess() {
  Test(DecoratorParenthesizedExpressionTestImpl, 'method', /*isStatic=*/ false);
  Test(DecoratorParenthesizedExpressionTestImpl, 'getter', /*isStatic=*/ false);
  Test(DecoratorParenthesizedExpressionTestImpl, 'method', /*isStatic=*/ true);
  Test(DecoratorParenthesizedExpressionTestImpl, 'getter', /*isStatic=*/ true);
})();
