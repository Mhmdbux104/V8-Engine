// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

(function() {
  function foo(string) { return string.endsWith('a'); }

  %PrepareFunctionForOptimization(foo);
  assertEquals(false, foo(''));
  assertEquals(true, foo('a'));
  assertEquals(true, foo('ba'));
  assertEquals(false, foo('abc'));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(false, foo(''));
  assertEquals(true, foo('a'));
  assertEquals(true, foo('ba'));
  assertEquals(false, foo('abc'));
  assertOptimized(foo);
})();

(function() {
  function f() { return 'a'.startsWith('a', NaN); }

  f();
  f();
  %OptimizeFunctionOnNextCall(f);
  f();
})();

(function () {
  let wasCalled = false;
  const obj = {
    [Symbol.toPrimitive]: () => wasCalled = true
  };

  ''.startsWith('a', obj);
  assertTrue(wasCalled);
})();
