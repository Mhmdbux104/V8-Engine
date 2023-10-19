// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax

// This is a regression test where the side data got out of sync.
(async () => {
    // Will fail because of TDZ.
    assertThrowsAsync(%RuntimeEvaluateREPL('myLet; let myLet = 42;'));
    assertThrowsAsync(%RuntimeEvaluateREPL('myLet = 8;'));
    await %RuntimeEvaluateREPL('let myLet = 33;');
})().catch(e => {
    print(e);
    print(e.stack);
    %AbortJS("Async test is failing");
});
