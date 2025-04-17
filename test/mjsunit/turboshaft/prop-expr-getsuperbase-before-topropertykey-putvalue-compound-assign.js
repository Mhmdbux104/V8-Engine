// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This test from Test262
// Flags: --allow-natives-syntax


var proto = {
  p: 1,
};

var proto2 = {
  p: -1,
};

var obj = {
  __proto__: proto,
  m() {
    return super[key] += 1;
  }
};

var key = {
  toString() {
    Object.setPrototypeOf(obj, proto2);
    return "p";
  }
};
%PrepareFunctionForOptimization(obj.m);

%OptimizeFunctionOnNextCall(obj.m);
assertEquals(obj.m(), 2);
