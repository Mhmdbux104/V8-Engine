// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --always-opt --type-profile --ignition --turbo

const source =
  `
function f(a, b, c) {
  return 'bye';
};
f({}, [], true);
f(3, 2.3, {a: 42});
f(undefined, null, Symbol('hello'));
`;

let {session, contextGroup, Protocol} = InspectorTest.start("Test collecting type profile data with Profiler.takeTypeProfile.");

// InspectorTest.log("Test collecting type profile data with Profiler.takeTypeProfile.");

function Log(message) {
  return InspectorTest.logMessage(message);
}

InspectorTest.runTestSuite([
  function testTypeProfile(next)
  {
    Protocol.Runtime.enable()
    .then(() => Protocol.Runtime.compileScript({ expression: source, sourceURL: arguments.callee.name, persistScript: true }))
    .then((result) => Protocol.Runtime.runScript({ scriptId: result.result.scriptId }))
    .then(Protocol.Profiler.enable)
    .then(() => Protocol.Profiler.takeTypeProfile())

    .then(Protocol.Profiler.takeTypeProfile)
    .then(Log)
    .then(Protocol.Profiler.disable)
    .then(Protocol.Runtime.disable)
    .then(next);
  }
]);
