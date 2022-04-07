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
  await dumpWebDriverValue("(undefined)");
  await dumpWebDriverValue("(null)");
  await dumpWebDriverValue("('foo')");
  await dumpWebDriverValue("[true, false]");
  // Number.
  await dumpWebDriverValue("[123, 0.56, -0, +Infinity, -Infinity, NaN]");
  // BigInt.
  await dumpWebDriverValue("[123n, 1234567890n]");
  // Symbol.
  await dumpWebDriverValue("Symbol('foo')");
  // TODO(sadym): add test for `internallocation`.

  // Function.
  await dumpWebDriverValue("[function qwe(){}, ()=>{}]");

  // TODO(sadym): add test for embedder implemented custom serialization.

  // Array.
  await dumpWebDriverValue("[[42,101], new Array()]");

  // RegExp.
  await dumpWebDriverValue("[new RegExp('ab+c'), new RegExp('ab+c', 'ig')]");

  // Date.
  await dumpWebDriverValue("[new Date('Thu Apr 07 2022 16:16:25 GMT+1100'), new Date('Thu Apr 07 2022 16:16:25 GMT-1100')]");

  // Error.
  await dumpWebDriverValue("[new Error(), new Error('qwe')]");

  // TODO(sadym): add test for map.
  // TODO(sadym): add test for set.
  // TODO(sadym): add test for weakmap.
  // TODO(sadym): add test for weakset.
  // TODO(sadym): add test for iterator.
  // TODO(sadym): add test for generator.
  // TODO(sadym): add test for proxy.
  // TODO(sadym): add test for promise.
  // TODO(sadym): add test for typedarray.
  // TODO(sadym): add test for arraybuffer.
  await dumpWebDriverValue("({null: null,string: 'foo',bool: true,number: 123,bigint: 123n,symbol: Symbol('foo'),function: () => {},array:[1]})");

  InspectorTest.completeTest();
})()

async function dumpWebDriverValue(expression) {
  const result = await Protocol.Runtime.evaluate({
    expression,
    generateWebDriverValue: true
  });
  if (result && result.result && result.result.result && result.result.result.webDriverValue) {
    InspectorTest.logMessage(expression+":");
    InspectorTest.logMessage(result.result.result.webDriverValue);
  } else {
    InspectorTest.log("...no webDriverValue...");
    InspectorTest.logMessage(result);
  }
}
