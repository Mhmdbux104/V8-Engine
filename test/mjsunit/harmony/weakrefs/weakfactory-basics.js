// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs

(function TestConstruct() {
  let f = new WeakFactory();
  // This tests that the prototype (containing toString) is set up correctly.
  assertEquals(f.toString(), "[object WeakFactory]");
})();

(function TestConstructorCallAsFunction() {
  let caught = false;
  let message = "";
  try {
    let f = WeakFactory();
  } catch (e) {
    message = e.message;
    caught = true;
  } finally {
    assertTrue(caught);
    assertEquals(message, "Constructor WeakFactory requires 'new'");
  }
})();
