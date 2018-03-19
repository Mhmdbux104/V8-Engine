// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
    InspectorTest.start('Checks Runtime.referencedBy');

InspectorTest.runAsyncTestSuite([
  async function testSimple() {
    const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate({
      expression:
          `let objA = {name: 'A'}; let objB = {a: objA, name: 'B'}; objA`
    });
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate(
        {expression: `let objC = {a: objA, name: 'C'}`});
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate({expression: `objB.a = undefined`});
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objA');
    await Protocol.Runtime.evaluate(
        {expression: `let objD = {c: objC, name: 'D'}`});
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objA');
  },

  async function testCircular() {
    const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate({
      expression:
          `let objCircular = {name: 'circular'}; objCircular.a = objCircular; objCircular`
    });
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objCircular');
    await dumpAllReferencesFor(objectId);
    await dumpAllReferencesForUsingCommandLine('objCircular');
  }
]);

async function dumpAllReferencesFor(objectId) {
  const {result: {objects}} = await Protocol.Runtime.referencedBy({objectId});
  const {result: {result: {value}}} = await Protocol.Runtime.callFunctionOn({
    objectId: objects.objectId,
    functionDeclaration: 'function(){return this.map(v => v.name).sort();}',
    returnByValue: true
  });
  InspectorTest.log('references using protocol command:');
  InspectorTest.log(value);
}

async function dumpAllReferencesForUsingCommandLine(name) {
  const {result: {result: {objectId}}} = await Protocol.Runtime.evaluate(
      {includeCommandLineAPI: true, expression: `referencedBy(${name})`});
  const {result: {result: {value}}} = await Protocol.Runtime.callFunctionOn({
    objectId,
    functionDeclaration: 'function(){return this.map(v => v.name).sort();}',
    returnByValue: true
  });
  InspectorTest.log('references using command line api:');
  InspectorTest.log(value);
}
