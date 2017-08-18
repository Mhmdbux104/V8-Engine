// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --type-profile

const source =
  `
function f(n) {
};
f(5);
function g(a, b, c) {
  return 'bye';
};
class Tree {};
class Flower extends Tree{};
var f = new Flower();
f.constructor = {};
f.constructor.name = "Not a flower.";
g({}, [], f);
g(3, 2.3, {a: 42});
`;

let {session, contextGroup, Protocol} = InspectorTest.start("Test collecting type profile data with Profiler.takeTypeProfile.");

function Log(message) {
  return InspectorTest.logMessage(message);
}

InspectorTest.runAsyncTestSuite([
  async function testTypeProfile(next)
  {
    Protocol.Runtime.enable();
    let result = await Protocol.Runtime.compileScript({ expression: source, sourceURL: arguments.callee.name, persistScript: true });

    await Protocol.Runtime.runScript({ scriptId: result.result.scriptId });
    await Protocol.Profiler.enable();
    await session.logTypeProfile(await Protocol.Profiler.takeTypeProfile(), source);
    await Protocol.Profiler.disable();
    await Protocol.Runtime.disable();
  }
]);
