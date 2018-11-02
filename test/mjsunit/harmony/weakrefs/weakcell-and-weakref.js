// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs --expose-gc --noincremental-marking

let cleanup_called = false;
let cleanup = function(iter) {
  assertFalse(cleanup_called);
  let count = 0;
  let cells = [];
  for (wc of iter) {
    ++count;
    cells.push(wc);
  }
  assertEquals(2, count);
  assertTrue((cells[0] == weak_ref && cells[1] == weak_cell) ||
             (cells[1] == weak_ref && cells[0] == weak_cell));
  cleanup_called = true;
}

let wf = new WeakFactory(cleanup);
let weak_ref;
let weak_cell;
(function() {
  let o = {};
  weak_ref = wf.makeRef(o);
  weak_cell = wf.makeRef(o);
})();

// Since the WeakRef was created during this turn, it is not cleared by GC. The
// WeakCell is not cleared either, since the WeakRef keeps the target object
// alive.
gc();
assertNotEquals(undefined, weak_ref.deref());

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
