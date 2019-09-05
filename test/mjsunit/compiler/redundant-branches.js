// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Check if the branch elimination pass remove redundant branches.

function f1(i) {
  i = i | 0;
  if (i < 5) {
    if (i < 10) {
      // Always true
    } else {
      %TurbofanStaticAssert(false);
    }
  }
}
%PrepareFunctionForOptimization(f1);
f1(1); f1(10);
%OptimizeFunctionOnNextCall(f1);
f1(1); f1(10);

function f2(i) {
  i = i | 0;
  if (i < 5) {
    if (i > 10) {
      %TurbofanStaticAssert(false);
    } else {
      // Always true
    }
  }
}
%PrepareFunctionForOptimization(f2);
f2(1); f2(10);
%OptimizeFunctionOnNextCall(f2);
f2(1); f2(10);

function f3(i) {
  i = i | 0;
  if (i < 5) {
  } else {
    if (i > 4) {
      // Always true
    } else {
      %TurbofanStaticAssert(false);
    }
  }
}
%PrepareFunctionForOptimization(f3);
f3(1); f3(10);
%OptimizeFunctionOnNextCall(f3);
f3(1); f3(10);

function f4(i) {
  i = i | 0;
  if (i < 5) {
  } else {
    if (i < 4) {
      %TurbofanStaticAssert(false);
    } else {
      // Always true
    }
  }
}
%PrepareFunctionForOptimization(f4);
f4(1); f4(10);
%OptimizeFunctionOnNextCall(f4);
f4(1); f4(10);
