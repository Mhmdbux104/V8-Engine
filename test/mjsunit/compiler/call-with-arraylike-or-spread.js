// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbo-optimize-apply

// Tests for optimization of CallWithSpread and CallWithArrayLike.

// Test JSCallReducer::ReduceJSCallWithArrayLike.
(function () {
  "use strict";
  function sum_js3(a, b, c) { return a + b + c; }
  function foo(val) {
    return sum_js3.apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();

// Test JSCallReducer::ReduceJSCallWithSpread.
(function () {
  "use strict";
  function sum_js3(a, b, c) { return a + b + c; }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    return sum_js3(...numbers);
  }

  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();

// Test JSCallReducer::ReduceJSConstructWithArrayLike.
(function () {
  "use strict";
  function Sum3(a, b, c) {
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    let sum3 = Reflect.construct(Sum3, numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();

// Test JSCallReducer::ReduceJSConstructWithSpread.
(function () {
  "use strict";
  function Sum3(a, b, c) {
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    let sum3 = new Sum3(...numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();

// Test apply on JSCreateClosure.
(function () {
  "use strict";
  function foo_closure() {
    return function(a, b, c) {
      return a + b + c;
    }
  }
  function foo(val) {
    return foo_closure().apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(foo_closure);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo_closure);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();
/*
// Test apply on bound function (JSCreateBoundFunction).
(function () {
  "use strict";
  function foo_bind() {
    return function (a, b, c) {
      return this.x + a + b + c;
    }.bind({ x: 0 });
  }
  function foo(val) {
    return foo_bind().apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(foo_bind);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo_bind);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
})();
*/
