// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

class C extends Object {
}

function bar(c) {
  c.bla;
}

function foo() {
  let c = new C(...arguments);
  bar(c);
}
%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(C);
bar({});
bar({a:1});
bar({aa:1});
bar({aaa:1});
bar({aaaa:1});
bar({aaaaa:1});

function main() {
  %PrepareFunctionForOptimization(foo);
  foo(1,2,3);
  foo(1,2,3);
  %OptimizeFunctionOnNextCall(foo);
  foo(1,2,3);
};

%PrepareFunctionForOptimization(main);
main();
main();
%OptimizeFunctionOnNextCall(main);
main();
