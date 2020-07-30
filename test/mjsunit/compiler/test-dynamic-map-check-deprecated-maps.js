// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboprop --dynamic-map-checks --opt --no-always-opt

function f(o) {
  return o.b;
}

var o = {a:10, b:20};
var o1 = {a:10, b:20};
var o2 = {a:10, b:20};
%PrepareFunctionForOptimization(f);
f(o);
%OptimizeFunctionOnNextCall(f);
f(o);
assertOptimized(f);
f(o);

// deprecated O's map.
o1.b = 10.23;
// deoptimizes but retains code.
f(o1);
assertOptimized(f);

// deoptimizes and discards code.
f(o);
f(o);
assertUnoptimized(f);

// when we reoptimize we should include code for migrating deprecated maps.
%PrepareFunctionForOptimization(f);
%OptimizeFunctionOnNextCall(f);
f(o);
assertOptimized(f);

f(o2);
f(o2);
assertOptimized(f);
