// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-gc --minor-gc-handle-js-weak-refs-weakly

(async function() {
  let weak_ref;

  // Create a long-lived WeakRef in an IIFE.
  (function() {
    let target = {};
    weak_ref = new WeakRef(target);
  })();

  // At this point, the target is garbage. A minor GC should be able to
  // reclaim it and clear the WeakRef.
  // We need to invoke GC asynchronously and wait for it to finish, so that
  // it doesn't need to scan the stack.
  await gc({ type: 'minor', execution: 'async' });

  // The WeakRef should have been cleared.
  assertEquals(undefined, weak_ref.deref());
})();
