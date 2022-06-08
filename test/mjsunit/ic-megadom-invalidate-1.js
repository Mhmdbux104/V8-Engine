// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --enable-mega-dom-ic --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan

// This tests checks that a function optimized using megadom IC gets deopted
// when the prototype chain of an API object changes.

function load(obj) {
  return obj.nodeType;
}
%PrepareFunctionForOptimization(load);

var a = new d8.dom.Div();
var b = new d8.dom.Div();
b.b = 1;

var c = new d8.dom.Div();
c.c = 1;

var d = new d8.dom.Div();
d.d = 1;

var e = new d8.dom.Div();
e.e = 1;

var f = new d8.dom.Div();
f.f = 1;

var changed = new d8.dom.Div();

const objs = [
  a, b, c, d, e, f, changed
];

function test() {
  let result = 0;
  for (let i = 0; i < objs.length; i++) {
    result += load(objs[i]);
  }

  return result;
}
%PrepareFunctionForOptimization(test);
let result = test();
assertEquals(7, result);

%OptimizeFunctionOnNextCall(test);
result = test();
assertEquals(7, result);
assertOptimized(test);

// Change the prototype chain of an API object.
Object.setPrototypeOf(changed, {nodeType: '_change'});

result = test();
assertEquals('6_change', result);
assertUnoptimized(test);
