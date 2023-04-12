// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --maglev-inlining --jit-fuzzing --single-threaded

function f0(a1, a2) {
    if (typeof a2 === "object") {
        a2.equals();
    }
}
function f7() {
}
const t8 = Object.prototype;
t8.equals = f7;
const o11 = {
};
const o12 = {
};
f0(o11, o12);
const o14 = {
};
const o15 = {
};
f0(o14, o15);
for (let i18 = 0;
    (() => {
        let v19 = 10;
        v19++;
        return !f0(i18, v19);
    })();
    ) {
}
