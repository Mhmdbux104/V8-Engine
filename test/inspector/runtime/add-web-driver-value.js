// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const { session, contextGroup, Protocol } =
  InspectorTest.start('RemoteObject.CustomPreview');

(async function test() {
  Protocol.Runtime.enable();
  Protocol.Runtime.onConsoleAPICalled(m => InspectorTest.logMessage(m));

  InspectorTest.log('Dump webDriverValues...');

  // PrimitiveValue.
  await testExpression("(undefined)");
  await testExpression("(null)");
  await testExpression("('foo')");
  await testExpression("[true, false]");

  // Number.
  await testExpression("[123, 0.56, -0, +Infinity, -Infinity, NaN]");

  // BigInt.
  await testExpression("[123n, 1234567890n]");

  // Symbol.
  await testExpression("Symbol('foo')");

  // Function.
  await testExpression("[function qwe(){}, ()=>{}]");

  // Array.
  await testExpression("[1,2]");
  await testExpression("(new Array(1,2))");

  // RegExp.
  await testExpression("[new RegExp('ab+c'), new RegExp('ab+c', 'ig')]");

  // Date.
  await testExpression("[new Date('Thu Apr 07 2022 16:16:25 GMT+1100'), new Date('Thu Apr 07 2022 16:16:25 GMT-1100')]");

  // Error.
  await testExpression("[new Error(), new Error('qwe')]");

  // Map.
  await testExpression("(new Map([['keyString1', {valueObject1: 1}], [{keyObject2: 2}, 'valueString2'], ['keyString3', new Array()]]))");

  // WeakMap.
  await testExpression("(new WeakMap([[{valueObject1: 1}, 'keyString1'],[{valueObject2: 2}, 'keyString2']]))");

  // Set.
  await testExpression("(new Set([{valueObject1: 1}, 'valueString2', new Array()]))");

  // Weakset.
  await testExpression("(new WeakSet([{valueObject1: 1}, {valueObject2: 2}]))");

  // Proxy.
  await testExpression("(new Proxy({}, ()=>{}))");

  // Promise.
  await testExpression("(new Promise(()=>{}))");

  // Typedarray.
  await testExpression("(new Uint16Array())");

  // ArrayBuffer.
  await testExpression("(new ArrayBuffer())");

  // Object.
  await testExpression("({nullKey: null, stringKey: 'foo',boolKey: true,numberKey: 123,bigintKey: 123n,symbolKey: Symbol('foo'),functionKey: () => {},arrayKey:[1]})");

  // Object in-depth serialization.
  await testExpression("({key_level_1: {key_level_2: {key_level_3: 'value_level_3'}}})");

  InspectorTest.completeTest();
})()

async function testExpression(expression) {
  const evaluateResult = await Protocol.Runtime.evaluate({
    expression,
    generateWebDriverValue: true
  });
  dumpResult("Runtime.evaluate " + expression, evaluateResult);

  const objectId = (await Protocol.Runtime.evaluate({
    expression: "({})",
    generateWebDriverValue: true
  })).result.result.objectId;

  const callFunctionOnResult = await Protocol.Runtime.callFunctionOn({
    functionDeclaration: "()=>{return " + expression + "}",
    objectId,
    generateWebDriverValue: true
  });

  dumpResult("Runtime.callFunctionOn " + expression, callFunctionOnResult);

}

function dumpResult(prefix, result) {
  InspectorTest.logMessage(prefix + ":");
  if (result && result.result && result.result.result && result.result.result.webDriverValue) {
    InspectorTest.logMessage(result.result.result.webDriverValue);
  } else {
    InspectorTest.log("...no webDriverValue...");
    InspectorTest.logMessage(result);
  }
}
