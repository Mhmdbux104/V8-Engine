// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

"use strict";

function f(a, b, c) {
  let x = BigInt.asUintN(64, a + b);
  try {
    x + c;
  } catch(_) {
    eval();
  }
}

%PrepareFunctionForOptimization(f);
f(3n, 5n);
f(8n, 12n);
%OptimizeFunctionOnNextCall(f);
f(2n, 3n);
