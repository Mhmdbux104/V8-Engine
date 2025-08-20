// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax  --no-lazy-feedback-allocation --maglev-non-eager-inlining --max-maglev-inlined-bytecode-size-small=0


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



// // let o = { x: 42 }
// // o.x = 4;
// function empty() {}
// function bar(o) {
//   return o.x;
// }
// function foo() {
//   let o = { x: 42 }
//   let a = o.x;
//   o.x = a + a; // Write the o.x load to KNA.
//   let b = bar(o); // Reads the load prop from KNA.
//   return a + b + 4.2;
// }
// %PrepareFunctionForOptimization(empty);
// %PrepareFunctionForOptimization(bar);
// %PrepareFunctionForOptimization(foo);
// print(foo());
// print(foo());
// %OptimizeMaglevOnNextCall(foo);
// print(foo());


var g1;
const g2 = { [Symbol.toPrimitive]() { return 42; } };
let countCalls = 0;

function set_alloc_time(timeout, inline) {
  if (countCalls++ < 20) {
    %SetAllocationTimeout(-1, timeout, inline);
  }
};

function foo(f, {
  input: input,
  check: check
}) {
  try {
    let x;
    try {
      x = {
        value: f(input),
        exception: false
      };
    } catch (e) {
      x = {
        value: e,
        exception: true
      };
    }
    set_alloc_time(177, false);
    check(x);
  } catch (e) {}
}

function bar(input,) {
  function check(o) {
    try {
      g1(`${o.value}`);
    } catch (e) {}
  }
  return {
    input: input,
    check: check
  };
}

function main(x, ...xs) {
  try {
    for (let i = 0; i < xs.length; ++i) {
      %PrepareFunctionForOptimization(x);
      foo(x, xs[i]);
      %OptimizeFunctionOnNextCall(x);
      for (let j = 0; j < xs.length; ++j) {
        foo(x, xs[j]);
      }
      %DeoptimizeFunction(x);
    }
  } catch (e) {}
}

try {
  main(x => x,  bar(1), bar(""), bar(8.4), bar(null, 0), bar(g2));
} catch (e) {}
