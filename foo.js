// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax  --no-lazy-feedback-allocation --maglev-non-eager-inlining --max-maglev-inlined-bytecode-size-small=0

// let seed = 0;
// seed = 49734321;

// function foo() {
//   // Robert Jenkins' 32 bit integer hash function.
//   seed = ((seed + 0x7ed55d16) + (seed << 12))  & 0xffffffff;
//   seed = ((seed ^ 0xc761c23c) ^ (seed >>> 19)) & 0xffffffff;
//   seed = ((seed + 0x165667b1) + (seed << 5))   & 0xffffffff;
//   seed = ((seed + 0xd3a2646c) ^ (seed << 9))   & 0xffffffff;
//   seed = ((seed + 0xfd7046c5) + (seed << 3))   & 0xffffffff;
//   seed = ((seed ^ 0xb55a4f09) ^ (seed >>> 16)) & 0xffffffff;
//   return (seed & 0xfffffff) / 0x10000000;
// }

// // function foo() {
// //   return seed + ((seed + 0x7ed55d16) & 0xffffffff);
// // }

// // function foo() {
// //   return (seed + 0x7ed55d16) & 0xfffffff;
// // }

// %PrepareFunctionForOptimization(foo);
// foo();
// foo();
// %OptimizeMaglevOnNextCall(foo);
// foo();

// let x = 0;
// x = 42;
// function bar() {
//   return x + 1;
// }

// function foo() {
//   return bar() + 1.1;
// }

// %PrepareFunctionForOptimization(bar);
// %PrepareFunctionForOptimization(foo);
// print(foo());
// %OptimizeMaglevOnNextCall(foo);
// print(foo());

// function f1() {
//   try {
//     return function (a, b) {
//       return a + b;
//     };
//   } catch (e) {}
// }
// function f2(a, b,) {
//   return f1()(a, b);
// }
// // %PrepareFunctionForOptimization(f1);
// %PrepareFunctionForOptimization(f2);
// f2();
// print(f2());
// %OptimizeMaglevOnNextCall(f2);
// print(f2());



// function wrap(f) {
//   return f();
// }

// function foo(value) {
//   print(value instanceof RegExp);
// };

// function bar() {
//   let arr = wrap(() => []);
//   arr.__proto__ = RegExp();
//   foo(arr);
// }

// bar();
// bar();
// %OptimizeFunctionOnNextCall(bar);
// bar();


// function a() {
//     let b
//     for (; ;
//     ) {
//         var c = b
//         for (d = 0; d < 5; d++)
//             b = f(c)
//         b = e(b)
//     }
// }
// function e(g) {
//     g >> 6
//     return 6
// }
// function f(h, i) {
//     const j = h | i
//     return j
// }
// a()

let val = -1;
function foo() {
  val += 2147483648;
}

%PrepareFunctionForOptimization(foo);
foo();
%OptimizeFunctionOnNextCall(foo);
foo();
assertEquals(val, 4294967295);
