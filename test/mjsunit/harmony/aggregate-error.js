// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-promise-any

(function TestNoParameters() {
    let caught = false;
    try {
        // Can't omit the "errors" parameter; there's nothing to iterate.
        let error = new AggregateError();
        assertTrue(false);
    } catch (e) {
        caught = true;
    } finally {
        assertTrue(caught);
    }
})();
