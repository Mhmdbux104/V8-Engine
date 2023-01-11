// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --harmony-rab-gsab

function f0() {
    const o7 = {
        "maxByteLength": 2110270,
    };
    const v9 = new SharedArrayBuffer(1395, o7);
    const v11 = new DataView(v9);
    v11.setInt16();
    for (let v13 = 0; v13 < 68; v13++) {
    }
}
for (let v14 = 0; v14 < 100; v14++) {
    f0();
}
