// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let v0 = ({});
let a = 0;
for (let v0; ;) {
    for (var v1 = 0; (v1) <= (1); v1++) {
        if (a++ > 10000000) {
            // make sure the test can exit.
            break;
        }
        if (v1) {
            (Error.prepareStackTrace) = ((v2, v3) => v3);
        } else {
            delete Error.prepareStackTrace;
        }
    }
    if (a++ > 10000000) {
        // make sure the test can exit.
        break;
    }
}
