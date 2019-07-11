// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --no-always-opt

const r = RegExp('bla');
r.__proto__.exec = function() {
  return null;
}
Object.freeze(r.__proto__);

function foo(get_function) {
  r.test('string');
  if (get_function) {
    return r.test;
  }
}

%PrepareFunctionForOptimization(foo);
foo();
foo();
%OptimizeFunctionOnNextCall(foo);
let func = foo(true);
assertUnoptimized(func);
