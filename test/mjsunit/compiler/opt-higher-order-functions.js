// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --no-always-opt

"use strict";

const mathAbs = Math.abs;

function test(cs) {
  return mathAbs.call(undefined, cs);
}

%PrepareFunctionForOptimization(test);
test(42);
test(52);
%OptimizeFunctionOnNextCall(test);
test(12);
assertOptimized(test);
test("abc");
assertUnoptimized(test);


const str = "Hello World!";
const boundCharCodeAt = Function.prototype.call.bind(String.prototype.charCodeAt);

function TestFunctionBind(x) {
  return boundCharCodeAt(str, x);
}

%PrepareFunctionForOptimization(TestFunctionBind);
TestFunctionBind(3);
TestFunctionBind(9);
%OptimizeFunctionOnNextCall(TestFunctionBind);
TestFunctionBind(2);
assertOptimized(TestFunctionBind);
TestFunctionBind(100);
assertUnoptimized(TestFunctionBind);
