// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --maglev --maglev-osr --no-turbofan

// FIXME: the same test for turbofan

function foo() {
  // This will assert that the value initialization was tracked correctly.
  myLet++;
}

// Tier up to Maglev. We cannot use %OptimizeOsr() because we cannot
// do %PrepareFunctionForOptimization(top_level);
for (var i = 0; i < 5000; ++i) {
  //print(%GetCurrentFrameOptimizationStatus() & (1 << 19));
  // FIXME: when it's maglev, break.
}

// This is handled in Maglev code.
let myLet = 8;

foo();
