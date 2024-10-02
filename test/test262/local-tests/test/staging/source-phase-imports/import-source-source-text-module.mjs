// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
/*---
description: >
  GetModuleSource of SourceTextModule throws a ReferenceError.
esid: sec-source-text-module-record-getmodulesource
features: [source-phase-imports]
flags: [module, async]
includes: [asyncHelpers.js]
---*/

asyncTest(async function () {
  await assert.throwsAsync(
    ReferenceError,
    () => import.source('./module-simple_FIXTURE.js'),
    "Promise should be rejected with ReferenceError");
});
