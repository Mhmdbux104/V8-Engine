// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboprop --dynamic-map-checks --opt
// Flags: --no-always-opt

function f(o) {
  return o.b;
}

var o = {a:10, b:20};
var o1 = {a:10, b:20};
var o2 = {a:10, b:20};
var o3 = {a:10, b:20, c:30};
%PrepareFunctionForOptimization(f);
// Transition IC state to polymorphic.
f(o);
f(o3);
%OptimizeFunctionOnNextCall(f);
f(o);
assertOptimized(f);
f(o);

// Deprecates O's map.
o1.b = 10.23;
// Bailout when we see a new map.
f(o1);
assertOptimized(f);

// ICs don't drop deprecated maps in the polymoprhic case, so the IC has two
// different handlers, one for the old deprecated map and the other for new map.
// So the IC won't be minimorphic anymore and we deoptimize here.
f(o);
assertUnoptimized(f);
