// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-weak-refs

(function TestConstruct() {
  let f = new WeakFactory();
})();

(function TestConstructorCallAsFunction() {
  let caught = false;
  try {
    let f = WeakFactory();
  } catch {
    caught = true;
  } finally {
    assertTrue(caught);
  }
})();
