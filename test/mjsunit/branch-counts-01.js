// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-reorder-branches --allow-natives-syntax

function block1() {}
function block2() {}

function foo(a) {
  // JumpIfFalseAndUpdateFeedback; we jump ahead if the condition is not true.
  if (a == 0) {
    block1();
  }
  block2();
}
%PrepareFunctionForOptimization(foo);

foo(0);
foo(1);
foo(0);
foo(1);
foo(1);

const counts = %GetBranchCounts(foo);
assertEquals(3, counts[0]); // Did jump.
assertEquals(2, counts[1]); // Did not jump.
