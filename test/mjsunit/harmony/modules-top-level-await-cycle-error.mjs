// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags:--harmony-top-level-await --ignore-unhandled-promises

try {
  await import('./modules-top-level-await-cycle-error-skip.mjs');
  assertUnreachable();
} catch(e) {
  assertEquals(e.message, 'Error in modules-top-level-await-cycle-error-skip-throwing.mjs');
}
