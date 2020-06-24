// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} = InspectorTest.start("Checks that console.log objects include previews.");

contextGroup.addScript(`
function testFunction() {
  const wrappedBigInt = Object(BigInt(2));
  console.log(1n);
  console.log(wrappedBigInt);
  console.log([1n]);
  console.log([wrappedBigInt]);
  console.log(null, 1n, wrappedBigInt);

  const foo = { foo: 'foo' };
  console.log(foo);

  const bar = { bar: 'bar' };
  bar.__proto__ = foo;
  console.log(bar);

  const array = ['test', 'test2'];
  array.length = 10;
  array.foo = {};
  array[4] = 'test4';
  console.log(array);

  const crossReferencingArray1 = [1];
  const crossReferencingArray2 = [2, crossReferencingArray1];
  crossReferencingArray1.push(crossReferencingArray2);
  console.log(crossReferencingArray1);
}`);

Protocol.Runtime.onConsoleAPICalled(InspectorTest.logMessage);
Protocol.Runtime.enable();
Protocol.Runtime.evaluate({
  expression: "testFunction()" })
  .then(InspectorTest.logMessage)
  .then(InspectorTest.completeTest);
