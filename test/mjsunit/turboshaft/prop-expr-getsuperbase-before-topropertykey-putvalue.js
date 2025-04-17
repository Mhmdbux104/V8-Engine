// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This test from Test262
// Flags: --allow-natives-syntax

var result;

var proto = {
  set p(v) {
    result = "ok";
  },
};

var proto2 = {
  set p(v) {
    result = "bad";
  },
};

var obj = {
  __proto__: proto,
  m() {
    super[key] = 10;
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
obj.m();

assertEquals(result, "ok");
