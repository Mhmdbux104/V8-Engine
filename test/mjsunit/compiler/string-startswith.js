// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --noalways-opt

(function() {
  function foo(string, search) { return string.startsWith(search); }

  assertEquals(false, foo('', 'a'));
  assertEquals(true, foo('a', 'a'));
  assertEquals(false, foo('ba', 'a'));
  assertEquals(true, foo('abc', 'a'));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(false, foo('', 'a'));
  assertEquals(true, foo('a', 'a'));
  assertEquals(false, foo('ba', 'a'));
  assertEquals(true, foo('abc', 'a'));
  assertOptimized(foo);

  assertEquals(true, foo('abcd', 'ab'));
  assertUnoptimized(foo);
})();
