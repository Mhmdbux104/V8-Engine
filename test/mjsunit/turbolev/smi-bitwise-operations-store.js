// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbofan --turbolev --no-always-turbofan

function andAndStore(o, a, b) {
  return o.result = a & b;
}
%PrepareFunctionForOptimization(andAndStore);

{
const o = {};
andAndStore(o, 20, 25);
assertEquals(16, o.result);
}

{
const o = {};
andAndStore(o, 20, 30);
assertEquals(20, o.result);
}

%OptimizeFunctionOnNextCall(andAndStore);

{
const o = {};
andAndStore(o, 20, 40);
assertEquals(0, o.result);
}

assertOptimized(andAndStore);

function orAndStore(o, a, b) {
  return o.result = a | b;
}
%PrepareFunctionForOptimization(orAndStore);

{
const o = {};
orAndStore(o, 20, 25);
assertEquals(29, o.result);
}

{
const o = {};
orAndStore(o, 20, 30);
assertEquals(30, o.result);
}

%OptimizeFunctionOnNextCall(orAndStore);

{
const o = {};
orAndStore(o, 20, 40);
assertEquals(60, o.result);
}

assertOptimized(orAndStore);
