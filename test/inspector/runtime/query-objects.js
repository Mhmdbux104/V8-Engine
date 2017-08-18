// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let {session, contextGroup, Protocol} =
  InspectorTest.start('Checks Runtime.queryObjects');

InspectorTest.runAsyncTestSuite([
  async function testAll() {
    let contextGroup = new InspectorTest.ContextGroup();
    let session = contextGroup.connect();
    let Protocol = session.Protocol;
    InspectorTest.log('Quering objects..');
    let {result:{objects}} = await Protocol.Runtime.queryObjects({});
    objects.description = 'Array(x)';
    InspectorTest.logMessage(objects);
  },

  async function testClass() {
    let contextGroup = new InspectorTest.ContextGroup();
    let session = contextGroup.connect();
    let Protocol = session.Protocol;

    InspectorTest.log('Creating object with class FooClass..');
    Protocol.Runtime.evaluate({expression: `
class FooClass{constructor(v) { this.a = v; }};
objects = [new FooClass(1)];`});

    InspectorTest.log('Quering objects..');
    let {result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'FooClass'
    });
    let {result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.a).sort(); })',
      returnByValue: true});
    InspectorTest.log('Dump \'.a\' property of each objects..');
    InspectorTest.logMessage(value);

    InspectorTest.log('Adding another object..');
    Protocol.Runtime.evaluate({expression: 'objects.push(new FooClass(2))'});
    ({result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'FooClass'
    }));
    ({result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.a).sort(); })',
      returnByValue: true}));
    InspectorTest.log('Dump \'.a\' property of each objects..');
    InspectorTest.logMessage(value);
    session.disconnect();
  },

  async function testDerivedNewClass() {
    let contextGroup = new InspectorTest.ContextGroup();
    let session = contextGroup.connect();
    let Protocol = session.Protocol;

    InspectorTest.log('Creating object with class FooClass..');
    Protocol.Runtime.evaluate({expression: `
class FooClass{constructor() {}};
class BooClass extends FooClass{constructor(){super()}}
objects = [new FooClass()];`});

    InspectorTest.log('Quering objects..');
    let {result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'FooClass'
    });
    let {result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.constructor.name).sort(); })',
      returnByValue: true});
    InspectorTest.log('Dump \'.constructor.name\' property of each objects..');
    InspectorTest.logMessage(value);

    InspectorTest.log('Adding another object..');
    Protocol.Runtime.evaluate({expression: 'objects.push(new BooClass())'});
    ({result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'FooClass'
    }));
    ({result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.constructor.name).sort(); })',
      returnByValue: true}));
    InspectorTest.log('Dump \'.constructor.name\' property of each objects..');
    InspectorTest.logMessage(value);
    ({result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return (new Set(this)).size; })',
      returnByValue: true}));
    InspectorTest.log('Dump number of uniquer objects..');
    InspectorTest.logMessage(value);
    session.disconnect();
  },

  async function testNewFunction() {
    let contextGroup = new InspectorTest.ContextGroup();
    let session = contextGroup.connect();
    let Protocol = session.Protocol;

    InspectorTest.log('Creating object by calling new Foo()..');
    Protocol.Runtime.evaluate({expression: `
function Foo(v) { this.a = v; }
objects = [new Foo(1)];`});

    InspectorTest.log('Quering objects..');
    let {result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'Foo'
    });
    let {result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.a).sort(); })',
      returnByValue: true});
    InspectorTest.log('Dump \'.a\' of each objects..');
    InspectorTest.logMessage(value);

    InspectorTest.log('Adding another object..');
    Protocol.Runtime.evaluate({expression: 'objects.push(new Foo(2))'});
    ({result:{objects}} = await Protocol.Runtime.queryObjects({
      constructorName: 'Foo'
    }));
    ({result:{result:{value}}} = await Protocol.Runtime.callFunctionOn({
      objectId: objects.objectId,
      functionDeclaration: '(function(){ return this.map(o => o.a).sort(); })',
      returnByValue: true}));
    InspectorTest.log('Dump \'.a\' of each objects..');
    InspectorTest.logMessage(value);
    session.disconnect();
  }
]);
