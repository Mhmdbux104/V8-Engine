// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs --expose-gc --noincremental-marking --allow-natives-syntax

let cleanup_count = 0;
let cleanup_cells = [];
let cleanup = function(iter) {
  ++cleanup_count;
  for (wc of iter) {
    cleanup_cells.push(wc);
  }
}

let wf = new WeakFactory(cleanup);
let r = Realm.create();

let weak_cell;
let weak_cell_control;
(function() {
  let object_from_this_realm = {};
  weak_cell_control = wf.makeCell(object_from_this_realm);

  let object_from_different_realm = Realm.eval(r, "let o = {a: \"foo\"}; o;");
  weak_cell = wf.makeCell(object_from_different_realm);
  Realm.eval(r, "o = null;");
  // object_from_this_realm and object_from_different_realm go out of scope.
})();

gc();

%RunMicrotasks();

assertEquals(1, cleanup_count);
assertEquals(1, cleanup_cells.length);
assertEquals(weak_cell_control, cleanup_cells[0]);
