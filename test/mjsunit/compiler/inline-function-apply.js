// Copyright 2013 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// Flags: --allow-natives-syntax --turbo-optimize-apply

// Test inlining and deoptimization of function.apply(this, arguments)
// calls for which the exact number of arguments is known.
(function () {
  "use strict";
  function test(argumentsCount) {
    var dispatcher = {};
    var deoptimize = { deopt:false };
    dispatcher["const" + argumentsCount] = 0;
    dispatcher.func = C;

    function A(x,y) {
      var r = "A";
      if (argumentsCount == 1) r += B(10);
      if (argumentsCount == 2) r += B(10, 11);
      if (argumentsCount == 3) r += B(10, 11, 12);
      assertSame(1, x);
      assertSame(2, y);
      return r;
    }

    function B(x,y) {
      x = 0; y = 0;
      var r = "B" + dispatcher.func.apply(this, arguments);
      assertSame(argumentsCount, arguments.length);
      for (var i = 0; i < arguments.length; i++) {
        assertSame(10 + i, arguments[i]);
      }
      return r;
    }

    function C(x,y) {
      x = 0; y = 0;
      var r = "C"
      deoptimize.deopt;
      assertSame(argumentsCount, arguments.length);
      for (var i = 0; i < arguments.length; i++) {
        assertSame(10 + i, arguments[i]);
      }
      return r;
    }

    %PrepareFunctionForOptimization(A);
    assertEquals("ABC", A(1,2));
    assertEquals("ABC", A(1,2));
    %OptimizeFunctionOnNextCall(A);
    assertEquals("ABC", A(1,2));
    delete deoptimize.deopt;
    assertEquals("ABC", A(1,2));

    %DeoptimizeFunction(A);
    %ClearFunctionFeedback(A);
    %DeoptimizeFunction(B);
    %ClearFunctionFeedback(B);
    %DeoptimizeFunction(C);
    %ClearFunctionFeedback(C);
  }

  for (var a = 1; a <= 3; a++) {
    test(a);
  }
})();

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
