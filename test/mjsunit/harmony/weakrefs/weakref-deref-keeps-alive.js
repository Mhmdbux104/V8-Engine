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
let wf_control = new WeakFactory(() => {});
let wr;
let wr_control; // control WeakRef for testing what happens without deref
(function() {
  let o1 = {};
  wr = wf.makeRef(o1);
  let o2 = {};
  wr_control = wf_control.makeRef(o2);
})();

let strong = {a: wr.deref(), b: wr_control.deref()};

let timeout_func1 = function() {
  // We have a strong reference to the object, so it's not cleared yet.
  assertFalse(cleanup_called);
  strong = null;
  // Call deref inside a closure, trying to avoid accidentally storing a strong
  // reference into the object in the stack frame.
  (function() {
    wr.deref();
  })();
  gc();
  (function() {
    assertNotEquals(undefined, wr.deref());
    assertEquals(undefined, wr_control.deref());
  })();
  setTimeout(timeout_func2, 0);
}

let timeout_func2 = function() {
  // We can't assert that cleanup_called is false here since it's
  // possible that GC happened already and the cleanup function was called.
  gc();
  setTimeout(timeout_func3, 0);
}

let timeout_func3 = function() {
  // ... but at least now the cleanup function should be called.
  assertTrue(cleanup_called);
  assertEquals(undefined, wr.deref());
}

setTimeout(timeout_func1, 0);
