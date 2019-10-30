// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --stack-size=50

try {
  let i = 0;
  function f() {
    i++;
    if (i > 10) {
      %PrepareFunctionForOptimization(f);
      %OptimizeFunctionOnNextCall(f);
    }

    let sum = 0;
    for (let j = 0; j < 10; j++) {
      sum += j;
    }

    new Promise(f);
    return f.x;
  }
  f();
} catch (e) {
  console.log(e + undefined);
}
