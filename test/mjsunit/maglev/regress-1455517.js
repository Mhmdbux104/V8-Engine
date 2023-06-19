// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --maglev --jit-fuzzing

function f1() {
    return 615.5720999180407;
}
class C2 extends f1 {
}
const v3 = new C2();
Object.defineProperty(v3, "length", { value: 615.5720999180407 });
const v5 = ("o").normalize();
for (let v6 = 0; v6 < 10; v6++) {
    function F7(a9, a10, a11) {
        if (!new.target) { throw 'must be called with new'; }
        try { new a10(v3); } catch (e) {}
        a9.length;
    }
    new F7(v5, F7);
}
