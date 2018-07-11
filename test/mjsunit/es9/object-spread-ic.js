// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function testDoubleElements() {
  function f(src) { return {...src}; };
  var src = [1.5];
  src[0] = 1;

  // Uninitialized
  assertEquals({ 0: 1 }, f(src));

  // Monomorphic
  assertEquals({ 0: 1 }, f(src));
})();

(function testInObjectProperties() {
  function f(src) { return {...src}; };
  function C() { this.foo = "foo"; }
  var src;
  for (var i = 0; i < 10; ++i) {
    src = new C();
  }

  // Uninitialized
  assertEquals({ foo: "foo" }, f(src));

  // Monomorphic
  assertEquals({ foo: "foo" }, f(src));
})();

(function testInObjectProperties2() {
  function f(src) { return {...src}; };
  function C() {
    this.foo = "foo";
    this.p0 = "0";
    this.p1 = "1";
    this.p2 = "2";
    this.p3 = "3";
  }
  var src;
  for (var i = 0; i < 10; ++i) {
    src = new C();
  }

  // Uninitialized
  assertEquals({ foo: "foo", p0: "0", p1: "1", p2: "2", p3: "3" }, f(src));

  // Monomorphic
  assertEquals({ foo: "foo", p0: "0", p1: "1", p2: "2", p3: "3" }, f(src));
})();
