// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-lazy --harmony-class-fields
var p = [];

class F {
  x = 1;
  y = p;
  static x = 3;
}

let f = new F;
assertEquals(1, f.x);
assertEquals([], f.y);
assertEquals(3, F.x);

p.push(1);
assertEquals([1], f.y);


// class P {
//   x = function () { return 1; };
// }

// assertEquals(1, (new P).x());
