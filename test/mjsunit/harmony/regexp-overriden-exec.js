// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const r = RegExp('bla');
r.__proto__.exec = function() {
  return null;
}
Object.freeze(r.__proto__);

function foo() {
  return r.test('string');
}

%PrepareFunctionForOptimization(foo);
foo();
foo();
%OptimizeFunctionOnNextCall(foo);
foo();
