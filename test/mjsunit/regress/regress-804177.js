// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

a = [1];
function f() {
  return a;
}

b = Array.of.call(f);
b.unshift(1);
assertEquals(b, [1]);

a = [9,9,9,9];
b = Array.of.call(f,1,2);
b[4] = 1;
assertEquals(b, [1, 2, undefined, undefined, 1]);
