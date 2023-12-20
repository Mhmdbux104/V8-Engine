// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --maglev --maglev-osr --no-always-turbofan

// FIXME: the same test for turbofan

function foo() {
  // This will assert that the value initialization was tracked correctly.
  myLet++;
}

// Tier up to Maglev.
const topLevel = %GetFunctionForCurrentFrame();
%PrepareFunctionForOptimization(topLevel);

// Need a back edge for OSR to happen:
for (let i = 0; i < 3; ++i) {
  if (i == 1) {
    %OptimizeOsr();
  }
}

// This is handled in Maglev code.
let myLet = 8;
foo();
