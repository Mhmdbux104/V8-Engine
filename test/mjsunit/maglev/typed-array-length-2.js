// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-always-turbofan

function f() {
  let a = new Uint8Array(100);
  return a.length;
}

%PrepareFunctionForOptimization(f);

f();

%OptimizeMaglevOnNextCall(f);
const val = f();
assertEquals(100, val);

// FIXME: the same test with a larger array
