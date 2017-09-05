// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --type-profile

const source =
  `
function g(a, b, c) {
  return 'bye';
};
g({}, [], null);
`;

let {session, contextGroup, Protocol} = InspectorTest.start("Turn " +
  "Profiler.startTypeProfile on and off.");

InspectorTest.runAsyncTestSuite([
  async function testTypeProfile() {

    Protocol.Runtime.enable();
    let result = await Protocol.Runtime.compileScript({
      expression: source,
      sourceURL: arguments.callee.name, persistScript: true
    });
    await Protocol.Profiler.enable();
    // Start, run, take.
    await Protocol.Profiler.startTypeProfile();
    await Protocol.Runtime.runScript({scriptId: result.result.scriptId});

    let typeProfiles = await Protocol.Profiler.takeTypeProfile();
    await session.logTypeProfile(typeProfiles.result.result[0],
      source);

    // This should delete all data.
    await Protocol.Profiler.stopTypeProfile();

    await Protocol.Profiler.startTypeProfile();
    typeProfiles = await Protocol.Profiler.takeTypeProfile();
    // Should be empty because no code was run since start.
    await session.logTypeProfile(typeProfiles.result.result[0],
      source);
    await Protocol.Profiler.stopTypeProfile();


    await Protocol.Profiler.disable();
    await Protocol.Runtime.disable();
  },

]);
