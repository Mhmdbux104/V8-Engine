// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const { Protocol } = InspectorTest.start(`Test Runtime.getProperties timeout argument`);

(async function test() {
  {
    InspectorTest.log('Starting test');
    const result = await Protocol.Runtime.evaluate({
      expression: 'Array(2 ** 24).fill(0)',
    });
    InspectorTest.log(JSON.stringify(await Protocol.Runtime.getProperties({
      objectId: result.result.result.objectId,
      timeout: 1,
    })));
    InspectorTest.log('Test finished!');
  }
  InspectorTest.completeTest();
})();
