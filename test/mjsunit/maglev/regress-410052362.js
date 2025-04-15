// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --ignore-unhandled-promises

const v6 = new Uint32Array();
async function f7(a8, a9) {
  Object.defineProperty(a8, 98, { value: Uint32Array });
  ({"buffer":a9,"length":a9,} = v6);
}
%PrepareFunctionForOptimization(f7);
f7();
for (let v11 = 0; v11 < 2500; v11++) {
  f7(Int8Array);
}
