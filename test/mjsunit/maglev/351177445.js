// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

async function f1(x) {
  for (let i = 0; i < 1; i++) {
    i[i](23n, 12);
  }
  try {
    await "-4294967296";
  } catch {}
  Object.defineProperty(undefined,  undefined, {
    set: function (value) {x;}
  });
}
%PrepareFunctionForOptimization(f1);
f1();
%OptimizeFunctionOnNextCall(f1);
f1();
