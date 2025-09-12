// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --maglev-future

function foo(a, b) {
  return (a + b)|0;
}
%PrepareFunctionForOptimization(foo);

foo(0, 1);

%OptimizeMaglevOnNextCall(foo);

assertEquals(6, foo(6, 2));

assertEquals(1073741823, foo(1073741823, 1073741823));

// No deopts even if the addition overflows.
assertTrue(isMaglevved(foo));
