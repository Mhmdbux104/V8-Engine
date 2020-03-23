// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

const a = [0.1,0.2,,0.4,0.5];

function foo(x) {
  return x[2];
}

%PrepareFunctionForOptimization(foo);
assertEquals(foo(a), undefined);
assertEquals(foo(a), undefined);
%OptimizeFunctionOnNextCall(foo);
assertEquals(foo(a), undefined);
assertOptimized(foo);
