// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-set-methods

class C1 extends Set {
}
const v2 = new C1();
const v3 = new C1();
const v4 = new C1();
function F5(a7, a8, a9) {
    const v11 = a8.difference(a9);
    a9.add();
}
new F5(v4, v2, v3);
new F5(v3, v3, v2);
