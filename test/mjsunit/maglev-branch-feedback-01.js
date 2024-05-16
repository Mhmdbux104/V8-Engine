// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-reorder-branches

function block1() {}
function block2() {}

function foo(a) {
  let b = 1;
  if (a == 1000) { // Never taken.
    // Maglev can generate code for this branch even if it was never taken.
    b = 100;
  }
  block2();
  return b;
}
%PrepareFunctionForOptimization(foo);

for (let i = 0; i < 300; ++i) {
  foo(i);
}

%OptimizeMaglevOnNextCall(foo);
foo(1);

assertTrue(isMaglevved(foo));

foo(2);
assertTrue(isMaglevved(foo));

foo(1000);
assertFalse(isMaglevved(foo));
