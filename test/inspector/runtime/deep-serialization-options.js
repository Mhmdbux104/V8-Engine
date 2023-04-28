// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const { session, contextGroup, Protocol } =
  InspectorTest.start('RemoteObject.webDriverValue');

Protocol.Runtime.enable();
Protocol.Runtime.onConsoleAPICalled(m => InspectorTest.logMessage(m));

InspectorTest.runAsyncTestSuite([
  async function Object() {
    await testExpression("{key_level_1: {key_level_2: {key_level_3: 'value_level_3'}}}");
  }]);

async function testExpression(expression) {
  InspectorTest.logMessage("testing expression: " + expression);

  await testSerializationOptions(expression, { serialization: "deep" })
  await testSerializationOptions(expression, { serialization: "deep", maxDepth: 0 })
  await testSerializationOptions(expression, { serialization: "deep", maxDepth: 1 })
  await testSerializationOptions(expression, { serialization: "deep", maxDepth: 2 })
  await testSerializationOptions(expression, { serialization: "deep", maxDepth: 999 })
  await testSerializationOptions(expression, { serialization: "json" })
  await testSerializationOptions(expression, { serialization: "preview" })
  await testSerializationOptions(expression, { serialization: "idOnly" })
}

async function testSerializationOptions(expression, serializationOptions) {
  dumpResult(await serializeViaEvaluate(expression, serializationOptions));
  dumpResult(await serializeViaCallFunctionOn(expression, serializationOptions));
}

async function serializeViaEvaluate(expression, serializationOptions) {
  const command = {
    expression: "(" + expression + ")",
    serializationOptions
  };

  InspectorTest.logMessage("Runtime.evaluate " + JSON.stringify(command));
  return await Protocol.Runtime.evaluate(command);
}

async function serializeViaCallFunctionOn(expression, serializationOptions) {
  const objectId = (await Protocol.Runtime.evaluate({
    expression: "({})",
  })).result.result.objectId;

  const command = {
    functionDeclaration: "()=>{return " + expression + "}",
    objectId,
    serializationOptions
  };

  InspectorTest.logMessage(`Runtime.callFunctionOn( ${JSON.stringify(command)}) `);
  return await Protocol.Runtime.callFunctionOn(command);
}


function dumpResult(result) {
  InspectorTest.logMessage(result);
}
