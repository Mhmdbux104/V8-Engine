// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax --maglev
// Flags: --turbofan --no-always-turbofan

let myLet = 123;

function set(x) {
  myLet = x;
}
%PrepareFunctionForOptimization(set);
set(123);
%OptimizeMaglevOnNextCall(set);
set(123);
assertTrue(isMaglevved(set));

function get() {
  return myLet;
}

%PrepareFunctionForOptimization(get);
get(123);
%OptimizeFunctionOnNextCall(get);
get(123);

// Setting the same value won't deopt.
set(123);
assertOptimized(set);

%SystemBreak();
// Setting a different value will deoptimize both `set` and `get`.
set(124);
assertUnoptimized(set);
assertUnoptimized(get);

// FIXME: the same test for turbofan
