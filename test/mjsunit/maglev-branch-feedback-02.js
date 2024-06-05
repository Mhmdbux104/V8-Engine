// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-branch-feedback --maglev-branch-feedback-for-deopts
// Flags: --allow-natives-syntax --maglev --no-always-sparkplug

function foo(a) {
  let b = 1;
  // "Then" block never executed (the jump over it always executed).
  if (a != 0x33) {
    // Maglev can generate code for this branch even if it was never taken.
    b = 2;
  }
  return b;
}
%PrepareFunctionForOptimization(foo);
%CompileBaseline(foo);

for (let i = 0; i < 100; ++i) {
  foo(0x33);
}

%OptimizeMaglevOnNextCall(foo);
assertEquals(1, foo(0x33));

assertTrue(isMaglevved(foo));

assertEquals(1, foo(0x33));
assertTrue(isMaglevved(foo));

assertEquals(2, foo(0));
assertFalse(isMaglevved(foo));

// Test that there's no deopt loop.
%OptimizeMaglevOnNextCall(foo);
assertEquals(1, foo(0x33));

assertTrue(isMaglevved(foo));

// No deopt any more.
assertEquals(2, foo(0));
assertTrue(isMaglevved(foo));
