// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbo-optimize-apply --opt

// Tests for optimization of CallWithSpread and CallWithArrayLike.

// Test JSCallReducer::ReduceJSCallWithArrayLike.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    return sum_js3.apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(126, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSCallReducer::ReduceJSCallWithSpread.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    return sum_js3(...numbers);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(126, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSCallReducer::ReduceJSConstructWithArrayLike.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    let sum3 = Reflect.construct(Sum3, numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertEquals(126, foo(42));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSCallReducer::ReduceJSConstructWithSpread.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val % 999, val % 999, val];
    let sum3 = new Sum3(...numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertEquals(126, foo(42));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();

// Test apply on JSCreateClosure.
(function () {
  "use strict";
  var sum_got_interpreted = true;
  function foo_closure() {
    return function(a, b, c) {
      sum_got_interpreted = %IsBeingInterpreted();
      return a + b + c;
    }
  }
  const _foo_closure = foo_closure();
  %PrepareFunctionForOptimization(_foo_closure);

  function foo(val) {
    return foo_closure().apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(foo_closure);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo_closure);
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_got_interpreted);
  assertEquals(126, foo(42));
  assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

// Test apply on bound function (JSCreateBoundFunction).
(function () {
  "use strict";
  var sum_got_interpreted = true;
  function foo_bind() {
    return function (a, b, c) {
      sum_got_interpreted = %IsBeingInterpreted();
      return this.x + a + b + c;
    }.bind({ x: 0 });
  }
  function foo(val) {
    return foo_bind().apply(null, [val % 999, val % 999, val]);
  }

  %PrepareFunctionForOptimization(foo_bind);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo_bind);
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_got_interpreted);
  assertEquals(126, foo(42));
  //assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

//// Test apply on JSCheckClosure.
//(function () {
//  "use strict";
//  function make_sum3() {
//    return function (a, b, c) {
//      return a + b + c;
//    }
//  }
//  function foo(f, val) {
//    return f.apply(null, [val % 999, val % 999, val]);
//  }

//  const sum3 = make_sum3();
//  %PrepareFunctionForOptimization(sum3);

//  %PrepareFunctionForOptimization(foo);
//  foo(make_sum3(), 42); // feedback is JSFunction
//  foo(make_sum3(), 42); // feedback is FeedbackCell
//  %OptimizeFunctionOnNextCall(foo);
//  assertEquals(126, foo(make_sum3(), 42));
//})();
