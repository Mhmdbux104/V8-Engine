// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --maglev-reorder-branches --allow-natives-syntax

function block1() {}
function block2() {}

function foo(a) {
  // JumpIfToBooleanFalseAndUpdateFeedback; we jump ahead if the condition is
  // not true.
  if (a) {
    block1();
  }
  block2();
}

foo(1);
foo(1);
foo(0);
foo(1);
foo(1);

%DebugPrint(foo);

const counts = %GetBranchCounts(foo);
assertEquals(1, counts[0]); // Did jump.
assertEquals(4, counts[1]); // Did not jump.
