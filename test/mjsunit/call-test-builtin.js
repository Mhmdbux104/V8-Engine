// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function test(x) {
    return %CallTestBuiltin(x);
}

%PrepareFunctionForOptimization(test);
console.log(test(3.14159));
console.log(test("abc"));
%OptimizeFunctionOnNextCall(test);
console.log(test("def"));
console.log(test(42));
