// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

let a = 42;

function run(f) {
    %PrepareFunctionForOptimization(f);
    assertEquals(a, f());
    assertEquals(a, f());
    %OptimizeFunctionOnNextCall(f);
    assertEquals(a, f());
}

import('./test-concurrent-script-context-table-module.js')
    .then(({get_a}) => run(get_a)).catch(_ => {});
