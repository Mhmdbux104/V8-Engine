// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-gc
function spread(o) { return { ...o }; }

function C2() { this.p1 = 2; this.p2 = 3; }
function C3() { this.p3 = 4; this.p4 = 5; }

(function setupPolymorphicFeedback() {
  function C1() { this.p0 = 1; }
  assertEquals({ p0: 1 }, spread(new C1));
  assertEquals({ p1: 2, p2: 3 }, spread(new C2));
  assertEquals({ p3: 4, p4: 5 }, spread(new C3));
})();

gc(); // Clobber cached map in feedback[0]

function C4() { this.p0 = 4; }
assertEquals({ p0: 4 }, spread(new C4));
