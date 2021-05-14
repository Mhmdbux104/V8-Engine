// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbo-optimize-apply --opt

// These tests do not work well if this script is run more than once (e.g.
// --stress-opt); after a few runs the whole function is immediately compiled
// and assertions would fail. We prevent re-runs.
// Flags: --nostress-opt --no-always-opt

// Tests for optimization of CallWithSpread and CallWithArrayLike.
/*
// Test JSCallReducer::ReduceJSCallWithArrayLike.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    return sum_js3.apply(null, [val, val, val]);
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

// Test deopt when array size changes.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    let a = [val, val, val];
    a.push(42);
    return sum_js3.apply(null, a);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  // Here array size changes.
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  // Here it should deoptimize.
  assertEquals(126, foo(42));
  assertTrue(sum_js3_got_interpreted);
  // Now speculation mode prevents the optimization.
  %PrepareFunctionForOptimization(foo);
  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
  assertTrue(sum_js3_got_interpreted);
})();

// Test deopt when array map changes.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val, str) {
    let a = [val, val, val];
    if (str) {
      a[0] = str;
    }
    return sum_js3.apply(null, a);
  }

  %PrepareFunctionForOptimization(sum_js3);
  for (let i = 0; i < 5; i++) {
    %PrepareFunctionForOptimization(foo);
    assertEquals(126, foo(42, null));
    %OptimizeFunctionOnNextCall(foo);
    assertTrue(sum_js3_got_interpreted);
    assertEquals(126, foo(42, null));

    // Speculation mode prevents optimization.
    if (i < 3) {
      assertFalse(sum_js3_got_interpreted);
      assertOptimized(foo);
    } else {
      assertTrue(sum_js3_got_interpreted);
    }

    // This should deoptimize.
    assertEquals("v84242", foo(42, "v8"));
    assertTrue(sum_js3_got_interpreted);
  }
})();

// Test with double FixedArray.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    return sum_js3.apply(null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126.72, foo(42.24));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(126.72, foo(42.24));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test with empty array.
(function () {
  "use strict";
  var got_interpreted = true;
  function fortytwo() {
    got_interpreted = %IsBeingInterpreted();
    return 42;
  }
  function foo() {
    return fortytwo.apply(null, []);
  }

  %PrepareFunctionForOptimization(fortytwo);
  %PrepareFunctionForOptimization(foo);
  assertEquals(42, foo());
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(got_interpreted);
  assertEquals(42, foo());
  assertFalse(got_interpreted);
  assertOptimized(foo);
})();

// Test with empty array that changes size.
(function () {
  "use strict";
  var got_interpreted = true;
  function fortytwo() {
    got_interpreted = %IsBeingInterpreted();
    return 42 + arguments.length;
  }
  function foo() {
    let v = [];
    v.push(42);
    let result = fortytwo.apply(null, v);
    return result;
  }

  %PrepareFunctionForOptimization(fortytwo);
  %PrepareFunctionForOptimization(foo);
  assertEquals(43, foo(0));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(got_interpreted);
  assertEquals(43, foo(1));
  assertTrue(got_interpreted);
})();
*/
// Test Reflect.apply().
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    return Reflect.apply(sum_js3, null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(126, foo(42));
  //assertFalse(sum_js3_got_interpreted);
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
    const numbers = [val, val, val];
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

// Test spread call with more args.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c, d, e) {
    assertEquals(5, arguments.length);
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c + d + e;
  }
  function foo(val) {
    const numbers = [val, val, val];
    return sum_js3(val, val, ...numbers);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(210, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(210, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();
/*
// Test JSCallReducer::ReduceJSConstructWithArrayLike.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val, val, val];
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
    const numbers = [val, val, val];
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

// Test spread constructor with more args.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c, d, e) {
    assertEquals(5, arguments.length);
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c + d + e;
  }
  function foo(val) {
    const numbers = [val, val, val];
    let sum3 = new Sum3(val, val, ...numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(210, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertEquals(210, foo(42));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();
*/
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
    return foo_closure().apply(null, [val, val, val]);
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

// Test apply with JSBoundFunction
(function () {
  "use strict";
  var sum_got_interpreted = true;
  function sum_js3(a, b, c, d, e) {
    sum_got_interpreted = %IsBeingInterpreted();
    return this.x + a + b + c + d + e;
  }
  const f = sum_js3.bind({ x: 26 }, 11, 3);
  function foo(val) {
    return f.apply(null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(166, foo(42));
  assertTrue(sum_got_interpreted);

  %OptimizeFunctionOnNextCall(foo);
  assertEquals(166, foo(42));
  assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

// Test apply with nested bindings
(function () {
  "use strict";
  var sum_got_interpreted = true;
  function sum_js3(a, b, c, d, e) {
    sum_got_interpreted = %IsBeingInterpreted();
    return this.x + a + b + c + d + e;
  }
  const f = sum_js3.bind({ x: 26 }, 11).bind({ y: 0 }, 3);
  function foo(val) {
    return f.apply(null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(166, foo(42));
  assertTrue(sum_got_interpreted);

  %OptimizeFunctionOnNextCall(foo);
  assertEquals(166, foo(42));
  assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

// Test apply on bound function (JSCreateBoundFunction).
(function () {
  "use strict";
  var sum_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_got_interpreted = %IsBeingInterpreted();
    return this.x + a + b + c;
  }
  function foo(val) {
    return sum_js3.bind({ x: 0 }).apply(null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(126, foo(42));
  assertTrue(sum_got_interpreted);

  %OptimizeFunctionOnNextCall(foo);
  assertEquals(126, foo(42));
  assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

(function () {
  "use strict";
  var sum_got_interpreted = true;
  function sum_js3(a, b, c, d, e) {
    sum_got_interpreted = %IsBeingInterpreted();
    return this.x + a + b + c + d + e;
  }
  function foo(val) {
    return sum_js3.bind({ x: 0 }, 11, 3).apply(null, [val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(140, foo(42));
  assertTrue(sum_got_interpreted);

  %OptimizeFunctionOnNextCall(foo);
  assertEquals(140, foo(42));
  assertFalse(sum_got_interpreted);
  assertOptimized(foo);
})();

// Test call with array-like under-application.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c + arguments.length;
  }
  function foo(val) {
    return sum_js3.apply(null, [val, 11]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertTrue(isNaN(foo(42)));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertTrue(isNaN(foo(42)));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test call with array-like over-application.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    return sum_js3.apply(null, [val, 11, 3, 26, 6]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(56, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(56, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test call with spread under-application.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    const numbers = [val, val];
    return sum_js3(...numbers);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertTrue(isNaN(foo(42)));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertTrue(isNaN(foo(42)));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();

// Test call with spread over-application.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, c) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + c;
  }
  function foo(val) {
    const numbers = [val, 11, 3, 26, 6];
    return sum_js3(...numbers);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(56, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(56, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();
/*
// Test ConstructWithArrayLike under-application.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val, val];
    let sum3 = Reflect.construct(Sum3, numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertTrue(isNaN(foo(42)));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertTrue(isNaN(foo(42)));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSConstructWithArrayLike over-application.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val, 11, 3, 26, 6];
    let sum3 = Reflect.construct(Sum3, numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(56, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertEquals(56, foo(42));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSConstructWithSpread under-application.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val, val];
    let sum3 = new Sum3(...numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertTrue(isNaN(foo(42)));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertTrue(isNaN(foo(42)));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();

// Test JSConstructWithSpread over-application.
(function () {
  "use strict";
  var Sum3_got_interpreted = true;
  function Sum3(a, b, c) {
    Sum3_got_interpreted = %IsBeingInterpreted();
    this.result_ = a + b + c;
  }
  function foo(val) {
    const numbers = [val, 11, 3, 26, 6];
    let sum3 = new Sum3(...numbers);
    return sum3.result_;
  }

  %PrepareFunctionForOptimization(Sum3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(56, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(Sum3_got_interpreted);
  assertEquals(56, foo(42));
  assertFalse(Sum3_got_interpreted);
  assertOptimized(foo);
})();
*/
// Test calling function that has rest parameters.
(function () {
  "use strict";
  var sum_js3_got_interpreted = true;
  function sum_js3(a, b, ...moreArgs) {
    sum_js3_got_interpreted = %IsBeingInterpreted();
    return a + b + moreArgs[0] + moreArgs[1];
  }
  function foo(val) {
    return sum_js3.apply(null, [val, val, val, val, val, val]);
  }

  %PrepareFunctionForOptimization(sum_js3);
  %PrepareFunctionForOptimization(foo);
  assertEquals(168, foo(42));
  %OptimizeFunctionOnNextCall(foo);
  assertTrue(sum_js3_got_interpreted);
  assertEquals(168, foo(42));
  assertFalse(sum_js3_got_interpreted);
  assertOptimized(foo);
})();
