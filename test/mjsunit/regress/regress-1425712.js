// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

for (let v0 = 0; v0 < 5; v0++) {
    let v1 = 60157;
    for (let v2 = 0; v2 < 5; v2++) {
        let v3 = v2 + v1;
        v3--;
        const v5 = v3 || v1;
        v1 = v5;
        const v6 = %OptimizeOsr();
        (v5 >= v2 ? v5 : v2) - v5;
    }
}
