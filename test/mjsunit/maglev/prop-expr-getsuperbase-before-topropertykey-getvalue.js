// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This test from Test262
// Flags: --allow-natives-syntax --maglev


var proto = {
  p: "ok",
};

var proto2 = {
  p: "bad",
};

var obj = {
  __proto__: proto,
  m(active) {
    if (active) {
      return super[key];
    }
    return ""
  }
};

var key = {
  toString() {
    Object.setPrototypeOf(obj, proto2);
    return "p";
  }
};

%PrepareFunctionForOptimization(obj.m);
obj.m(false);

%OptimizeMaglevOnNextCall(obj.m);
obj.m(false);
assertTrue(isOptimized(obj.m));
assertEquals(obj.m(true), "ok");
assertFalse(isOptimized(obj.m));
