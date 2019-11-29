// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function isConstructor(value) {
  var p = new Proxy(value, { construct: () => ({}) });
  try {
    return new p, true;
  } catch(e) {
    return false;
  }
};

function testAccessorFunction(obj, prop, accessor) {
  var desc = Object.getOwnPropertyDescriptor(obj, prop);
  assertSame('function', typeof desc[accessor]);
  assertFalse(desc[accessor].hasOwnProperty('prototype'));
  assertFalse(isConstructor(desc[accessor]));
}

testAccessorFunction(WebAssembly.Global.prototype, "value", "get");
testAccessorFunction(WebAssembly.Global.prototype, "value", "set");
testAccessorFunction(WebAssembly.Instance.prototype, "exports", "get");
testAccessorFunction(WebAssembly.Memory.prototype, "buffer", "get");
testAccessorFunction(WebAssembly.Table.prototype, "length", "get");
