// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const {session, contextGroup, Protocol} =
    InspectorTest.start('Test for Runtime.createBinding.');

InspectorTest.runAsyncTestSuite([
  async function testBasic() {
    Protocol.Runtime.enable();

    InspectorTest.log('Replace console.debug by binding..');
    const {result:{bindingId}} = await Protocol.Runtime.createBinding();
    await Protocol.Runtime.callFunctionOn({
      objectId: bindingId,
      functionDeclaration: 'function() { console.debug = this; }'})

    InspectorTest.log('\nCall binding from page..');
    Protocol.Runtime.onBindingCalled(msg => InspectorTest.logMessage(msg));
    await Protocol.Runtime.evaluate({expression: `console.debug('1')`});

    InspectorTest.log('\nCall binding with non string argument..');
    const {result:{result:{value}}} = await Protocol.Runtime.evaluate({
      expression: 'console.debug(4)'
    });
    InspectorTest.log(value);

    InspectorTest.log('\nCall binding when runtime agent is disabled..');
    await Protocol.Runtime.disable();
    {
      const {result:{result:{value}}} = await Protocol.Runtime.evaluate({
        expression: `console.debug('4')`
      });
      InspectorTest.log(value);
    }
  },

  async function testTwoSessions() {
    const session1 = contextGroup.connect();
    const session2 = contextGroup.connect();
    session1.Protocol.Runtime.enable();
    session2.Protocol.Runtime.enable();
    session1.Protocol.Runtime.onBindingCalled(msg => {
      InspectorTest.log('binding called in session1');
      InspectorTest.logMessage(msg);
    });
    session2.Protocol.Runtime.onBindingCalled(msg => {
      InspectorTest.log('binding called in session2');
      InspectorTest.logMessage(msg);
    });

    InspectorTest.log('Install binding..');
    const {result:{bindingId}} = await session1.Protocol.Runtime.createBinding();
    await session1.Protocol.Runtime.callFunctionOn({
      objectId: bindingId,
      functionDeclaration: 'function() { console.send = this; }'})

    InspectorTest.log('\nCall binding..');
    await session1.Protocol.Runtime.evaluate({expression: `console.send('')`});

    InspectorTest.log('\nDisconnect session and call binding..');
    session1.disconnect();
    const {result:{result:{value}}} = await session2.Protocol.Runtime.evaluate({
      expression: `console.send('')`
    });
    InspectorTest.log(value);
  }
]);
