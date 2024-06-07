// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-branch-feedback
// Flags: --allow-natives-syntax --maglev --sparkplug

function block1() {}
function block2() {}

function foo(a) {
  // JumpIfToBooleanTrue; we jump ahead if "a" is truthy.
  if (!a) {
    block1();
  }
  block2();
}
%PrepareFunctionForOptimization(foo);
%CompileBaseline(foo);

foo(true);  // truthy
foo(undefined);  // falsy
foo({});  // truthy
foo(0);  // falsy
foo(null);  // falsy

const counts = %GetBranchCounts(foo);
assertEquals(2, counts[0]); // Did jump.
assertEquals(3, counts[1]); // Did not jump.
