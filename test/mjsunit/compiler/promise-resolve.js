// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

(function() {
  function foo() { return Promise.resolve(); }
  foo();
  foo();
  %OptimizeFunctionOnNextCall(foo);
  foo();
})();

(function() {
  function foo(x) { return Promise.resolve(x); }
  foo(1);
  foo(2);
  %OptimizeFunctionOnNextCall(foo);
  foo(3);
})();

(function() {
  function foo(x, y) { return Promise.resolve(x, y); }
  foo(1, 0);
  foo(2, 1);
  %OptimizeFunctionOnNextCall(foo);
  foo(3, 2);
})();

(function() {
  function foo(x) { return Promise.resolve({x}); }
  foo(1);
  foo(2);
  %OptimizeFunctionOnNextCall(foo);
  foo(3);
})();
