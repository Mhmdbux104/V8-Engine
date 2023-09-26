// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --maglev --jit-fuzzing --use-osr --maglev-inlining

(function () {
  function bar() {
    other = "hello";
  }
  for (var i = 0; i < 37; i++) {
    var other = undefined;
    bar();
    assertEquals("hello", other);
  }
})();
