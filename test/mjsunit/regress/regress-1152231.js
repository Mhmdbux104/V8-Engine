// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --lazy-feedback-allocation

function f2(v) {
  var p = v.prototype;
  Object.defineProperty(p, undefined, { });
  assertEquals(Object.getOwnPropertyNames(p)[5], "undefined");
}

function f22() {
  class class1 {
    a() {
    }
    get ['b']() {
    }
    c() {
    }
    d() {
    }
  }
  f2(class1);
};

f22();
