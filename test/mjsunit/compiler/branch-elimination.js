// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Branch elimination can compute bounds. These tests check that we compute
// the correct upper and lower bounds.
function function1(n) {
  if (n > 5) {
    if (n < 3) {
      return false;
    }
  }
  return true;
}

function function2(n) {
  if (n < 3) {
    if (n > 5) {
      return false;
    }
  }
  return true;
}

function function3() {
  for (var i = 0; i < 10; i++) {
    if (i > 5) {
      if (i < 3) {
        return false;
      }
    }
  }
  return true;
}

function function4() {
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
  assertTrue(f(1));
  assertTrue(f(7));
  %OptimizeFunctionOnNextCall(f);
  assertTrue(f(3));
  assertTrue(f(5));
}

test(function1);
test(function2);
test(function3);
test(function4);
