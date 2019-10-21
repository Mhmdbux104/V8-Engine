// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function opt(flag) {
  function inline() {
    (function () {
      flag()
    })();
    (flag) = 1;
  }
  inline();
}
assertThrows(opt, TypeError);
