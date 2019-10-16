// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-weak-refs --expose-gc --noincremental-marking

let cleanup_called = false;
let fg = new FinalizationGroup(iter => {
  [...iter];
  cleanup_called = true;
});

let weak_ref;

(function() {
  let o = {};
  weak_ref = new WeakRef(o);
  fg.register(o, "holdings");
  o = null;
})();

setTimeout(() => {
  gc();

  setTimeout(() => {
    assertTrue(cleanup_called);
  }, 0);
}, 0);
