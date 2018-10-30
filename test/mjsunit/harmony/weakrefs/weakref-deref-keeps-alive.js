// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs --expose-gc --noincremental-marking

let cleanup_called = false;
let cleanup = function(iter) {
  assertFalse(cleanup_called);
  let result = iter.next();
  assertEquals(result.value, wr);
  assertEquals(wr.deref(), undefined);
  assertFalse(result.done);
  result = iter.next();
  assertTrue(result.done);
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

let strong = wr.deref();

let timeout_func1 = function() {
  // We have a strong reference to the object, so it's not cleared yet.
  assertFalse(cleanup_called);
  strong = null;
  wr.deref();
  gc();
  setTimeout(timeout_func2, 0);
}

let timeout_func2 = function() {
  assertFalse(cleanup_called);
}

setTimeout(timeout_func1, 0);
