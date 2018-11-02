// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs --expose-gc --noincremental-marking

let cleanup_called = false;
let cleanup = function(iter) {
  assertFalse(cleanup_called);
  let count = 0;
  for (wc of iter) {
    ++count;
    assertEquals(undefined, wc.deref());
  }
  assertEquals(1, count);
  cleanup_called = true;
}

let wf = new WeakFactory(cleanup);
let wr;
(function() {
  let o = {};
  wr = wf.makeRef(o);
  // Don't deref here, we want to test that the creation is enough to keep the
  // WeakRef alive until the end of the turn.
})();

// Since the WeakRef was created during this turn, it is not cleared by GC.
gc();
assertNotEquals(undefined, wr.deref());

let timeout_func1 = function() {
  // If we don't deref the WeakRef here, and do GC, it'll be cleared before the
  // next turn. We can't assert that cleanup_called is false here since it's
  // possible that GC happened already and the cleanup function was called.
  gc();
  setTimeout(timeout_func2, 0);
}

let timeout_func2 = function() {
  // ... but at least now the cleanup function should be called.
  assertTrue(cleanup_called);
}

setTimeout(timeout_func1, 0);
