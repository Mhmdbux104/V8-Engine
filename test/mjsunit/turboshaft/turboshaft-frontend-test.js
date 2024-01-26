// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboshaft-frontend --turbofan
// Flags: --no-always-turbofan

function simple1() {
  return 0;
}

%PrepareFunctionForOptimization(simple1);
assertEquals(0, simple1());
%OptimizeFunctionOnNextCall(simple1);
assertEquals(0, simple1());

function simple2(x) {
  return x + 2;
}

%PrepareFunctionForOptimization(simple2);
assertEquals(5, simple2(3));
%OptimizeFunctionOnNextCall(simple2);
assertEquals(5, simple2(3));
assertOptimized(simple2);
assertEquals("a2", simple2("a"));
assertUnoptimized(simple2);

function simple3(x) {
  return x + 3.14159;
}

%PrepareFunctionForOptimization(simple3);
assertEquals(6.14159, simple3(3));
%OptimizeFunctionOnNextCall(simple3);
assertEquals(6.14159, simple3(3));
assertEquals(6, simple3((3 - 0.14159)));
assertOptimized(simple3);
assertEquals("a3.14159", simple3("a"));
assertUnoptimized(simple3);

function simple4(x) {
  return x + x;
}

%PrepareFunctionForOptimization(simple4);
assertEquals(6, simple4(3));
assertEquals(6n, simple4(3n));
assertEquals("33", simple4("3"));
%OptimizeFunctionOnNextCall(simple4);
assertEquals(6, simple4(3));
assertEquals(6n, simple4(3n));
assertEquals("33", simple4("3"));
assertOptimized(simple4);

function simple5(x) {
  let t = x;
  for(let i = 0; i < 5; ++i) {
    t = t + 2;
    t = t | 0;
  }
  return t;
}

%PrepareFunctionForOptimization(simple5);
assertEquals(13, simple5(3));
assertEquals(13, simple5(3.14159));
%OptimizeFunctionOnNextCall(simple5);
assertEquals(13, simple5(3));
assertEquals(13, simple5(3.14159));
assertOptimized(simple5);
assertEquals(8, simple5("a"));
assertUnoptimized(simple5);

