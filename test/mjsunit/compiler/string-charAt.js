// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --no-always-turbofan

(function() {
  function foo(n) { return "abc eFgH iskla iqi iiak".charAt(n); }
  %PrepareFunctionForOptimization(foo);
  assertEquals("a", foo(0));
  assertEquals("b", foo(1));
  assertEquals("c", foo(2));
  assertEquals(" ", foo(3));
  assertEquals("s", foo(10));
  assertEquals("", foo(100));
  assertEquals("", foo(-1));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals("a", foo(0));
  assertEquals("b", foo(1));
  assertEquals("c", foo(2));
  assertEquals(" ", foo(3));
  assertEquals("s", foo(10));
  assertEquals("", foo(100));
  assertEquals("", foo(-1));
  assertOptimized(foo);
})();
