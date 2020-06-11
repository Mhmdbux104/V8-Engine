// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// TurboFan optimizes variable limit. These tests check that we compute
// the correct upper and lower bounds.
function function1() {
  for (var i = 0; i < 10; i++) {
    if (i > 5) {
      if (i < 3) {
        return false;
      }
    }
  }
  return true;
}

function function2() {
  for (var i = 0; i < 10; i++) {
    if (i > 5.1) {
      if (i < 3.3) {
        return false;
      }
    }
  }
  return true;
}

function test(f) {
  %PrepareFunctionForOptimization(f);
  f();
  assertTrue(f());
  %OptimizeFunctionOnNextCall(f);
  assertTrue(f());
}

test(function1);
test(function2);
