// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function() {
  var s = "f";

  // 2^25 length.
  for (var i = 0; i < 25; i++) {
    s += s;
  }

  var ss = [...s];
})();
