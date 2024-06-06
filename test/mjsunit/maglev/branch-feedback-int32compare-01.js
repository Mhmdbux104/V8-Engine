// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-branch-feedback --maglev-branch-feedback-for-deopts
// Flags: --allow-natives-syntax --maglev --sparkplug

function TestIfBranchNeverTaken(f, ifBranchTakenValue, ifBranchNotTakenValue) {
  %PrepareFunctionForOptimization(f);
  %CompileBaseline(f);

  for (let i = 0; i < 100; ++i) {
    f(ifBranchNotTakenValue);
  }

  %OptimizeMaglevOnNextCall(f);
  assertEquals(1, f(ifBranchNotTakenValue));

  assertTrue(isMaglevved(f));

  assertEquals(1, f(ifBranchNotTakenValue));
  assertTrue(isMaglevved(f));

  assertEquals(2, f(ifBranchTakenValue));
  assertFalse(isMaglevved(f));

  // Test that there's no deopt loop.
  %OptimizeMaglevOnNextCall(f);
  assertEquals(1, f(ifBranchNotTakenValue));

  assertTrue(isMaglevved(f));

  // No deopt any more.
  assertEquals(2, f(ifBranchTakenValue));
  assertTrue(isMaglevved(f));
};

function f1(a) {
  let b = 1;
  // "Then" block never executed (the jump over it always executed).
  if (a == 0x33) {
    // Maglev can generate code for this branch even if it was never taken.
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f1, 0x33, 0);

function f2(a) {
  let b = 1;
  if (a != 0x33) {
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f2, 0, 0x33);

function f3(a) {
  let b = 1;
  if (a < 0x33) {
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f3, 0, 0x33);

function f4(a) {
  let b = 1;
  if (a <= 0x33) {
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f4, 0, 0x34);

function f5(a) {
  let b = 1;
  if (a > 0x33) {
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f5, 0x34, 0x33);

function f6(a) {
  let b = 1;
  if (a >= 0x33) {
    b = 2;
  }
  return b;
}

TestIfBranchNeverTaken(f6, 0x33, 0x32);
