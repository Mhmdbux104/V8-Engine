// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev

(function() {
  function test(o) {
    return Math.clz32(o.a);
  }

  %PrepareFunctionForOptimization(test);
  assertEquals(0, test({a:0xFFFFFFFF}));

  %OptimizeMaglevOnNextCall(test);
  assertEquals(32, test({a:0}));
  assertEquals(31, test({a:1}));
  assertEquals(30, test({a:2}));
  assertEquals(29, test({a:4}));
  assertEquals(28, test({a:8}));
  assertEquals(27, test({a:16}));
  assertEquals(26, test({a:32}));
  assertEquals(25, test({a:64}));
  assertEquals(32, test({a:NaN}));
  assertEquals(32, test({a:Infinity}));
  assertEquals(32, test({a:-Infinity}));
  assertEquals(32, test({a:-0.0}));
  assertEquals(32, test({a:0.0}));
  assertEquals(32, test({a:-1.06099789498857051171444456326E-314}));
  assertEquals(0, test({a:-543210.9876}));
  assertEquals(0, test({a:-128.0}));
  assertEquals(0, test({a:-1.0}));
  assertEquals(31, test({a:1.0}));
  assertEquals(25, test({a:64.0}));
  assertEquals(24, test({a:128.0}));
  assertEquals(12, test({a:543210.9876}));
  assertEquals(32, test({a:1.06099789498857051171444456326E-314}));

  assertTrue(isMaglevved(test));
})();
