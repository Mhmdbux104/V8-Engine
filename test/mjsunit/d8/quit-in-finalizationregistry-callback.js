// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-gc

// Test for crbug.com/v8/42204216: calling `quit()` inside a
// FinalizationRegistry callback should not hang.

const fr = new FinalizationRegistry(() => {
    quit();
});

fr.register({});

setTimeout(() => {
    gc({ type: "major" });

    // The FR callback should be called before this timeout, and that callback
    // will kill the process, so the timeout should never run.
    setTimeout(() => assertUnreachable());
});
