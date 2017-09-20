// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-lazy --harmony-class-fields
// var p = [];

// class F {
//   x = 1;
//   y = p;
//   static x = 3;
// }

// let f = new F;
// assertEquals(1, f.x);
// assertEquals([], f.y);
// assertEquals(3, F.x);

// p.push(1);
// assertEquals([1], f.y);

// let y = 2;
// class X {
//   y = 1;
//   z = function() { return y; };
//   x = function() { return this.y; };
// }

// let x = new X;
// assertEquals(2, x.z());
// assertEquals(1, x.x());

// class T {
//   t = this;
// }
// let t = new T;
// assertEquals(t, t.t);

// class Q {
//   q = new.target;
// }
// let q = new Q;
// assertEquals(undefined, q.q);

let c = 1;
class M {
  t = c;
  constructor(c = 2) {}
}

let m = new M;
assertEquals(1, m.t);
