// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function x() {
  let val = { foo: "bar" };
  val.toJSON = Date.prototype.toJSON;
  val.__proto__ = new Proxy([], {});
  return val;
}
assertEquals("[object Array]", toString.call(x()));

function y() {
  let val = { foo: "bar" };
  Object.defineProperty(val, "foo", {
    get: function () {}
  });
  val.toJSON = Date.prototype.toJSON;
  val.__proto__ = new Proxy([], {});
  return val;
}
%PrepareFunctionForOptimization(y);
assertEquals("[object Array]", toString.call(y()));
