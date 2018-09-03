// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test spreading of holey arrays. Holes should be replaced with undefined.

(function () {
  var a = [,];

  assertNotEquals(undefined, Object.getOwnPropertyDescriptor([...a], 0));
  assertNotEquals(undefined, Object.getOwnPropertyDescriptor([2, ...a], 1));
  assertEquals([,], [...a]);
})();
