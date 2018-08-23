// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const {Protocol} = InspectorTest.start(`Test Runtime.getProperties's timeout argument`);

(async function test(){
  {
    InspectorTest.log('Starting test')
    const result = await Protocol.Runtime.evaluate({
      expression: 'Array.from({ length: 100000 }, (_, i) => i)',
    });
    await Prototol.Runtime.getProperties({
      objectId: result.result.objectId,
      timeout: 0
    });
    InspectorTest.log('Test finished!');
  }
  InspectorTest.completeTest();
})();
