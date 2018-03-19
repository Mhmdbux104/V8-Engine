// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Checks Runtime.retainers');

InspectorTest.runAsyncTestSuite([
  async function testSimple() {
    const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate({
      expression:
          `let objA = {name: 'A'}; let objB = {a: objA, name: 'B'}; objA`
    });
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate(
        {expression: `let objC = {a: objA, name: 'C'}`});
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate({expression: `objB.a = undefined`});
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate(
        {expression: `let objD = {c: objC, name: 'D'}`});
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objA');
  },

  async function testCircular() {
    const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate({
      expression:
          `let objCircular = {name: 'circular'}; objCircular.a = objCircular; objCircular`
    });
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objCircular');
    await dumpAllRetainersFor(objectId);
    await dumpAllRetainersForUsingCommandLine('objCircular');
  }
]);

async function dumpAllRetainersFor(objectId) {
  const {result: {objects}} = await Protocol.Runtime.retainers({objectId});
  const {result: {result: {value}}} = await Protocol.Runtime.callFunctionOn({
    objectId: objects.objectId,
    functionDeclaration: 'function(){return this.map(v => v.name).sort();}',
    returnByValue: true
  });
  InspectorTest.log('Retainers using protocol command:');
  InspectorTest.log(value);
}

async function dumpAllRetainersForUsingCommandLine(name) {
  const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate(
      {includeCommandLineAPI: true, expression: `retainers(${name})`});
  const {result: {result: {value}}} = await Protocol.Runtime.callFunctionOn({
    objectId,
    functionDeclaration: 'function(){return this.map(v => v.name).sort();}',
    returnByValue: true
  });
  InspectorTest.log('Retainers using command line api:');
  InspectorTest.log(value);
}
