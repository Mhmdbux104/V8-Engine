// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-turbofan

function f() {
  let a = new Uint8Array(100);
  for (let i = 0; i < a.length; ++i) {
    a[i] = 1;
  }
  return a;
}
%PrepareFunctionForOptimization(f);

f();

%OptimizeMaglevOnNextCall(f);
const a = f();
assertEquals(100, a.length);
assertTrue(isMaglevved(f));

// If we create a large JSTypedArray (length doesn't fit in Smi), we'll deopt because the large length
// doesn't match the existing feedback for "i < a.length".
const largeLength = 8589934592;
const a2 = f(largeLength);
assertEquals(largeLength, a2.length);
assertFalse(isMaglevved(f));
