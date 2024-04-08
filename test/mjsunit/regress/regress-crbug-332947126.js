// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Ensure normalization involving a proto tansition works.

function f2() {
    const o5 = {
    };
    return o5;
}
const v6 = f2();
const v7 = f2();
function f8(a9) {
    const o12 = {
        "h": v6,
        ...v7,
        "a": a9,
        get g() {
        },
        __proto__: v7,
    };
}
f8(-1024);
f8(1094813926);
