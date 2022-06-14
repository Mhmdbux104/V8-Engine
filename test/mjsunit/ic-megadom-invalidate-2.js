// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --enable-mega-dom-ic --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan

// This tests checks that a function optimized using megadom IC gets deopted
// when the property we've optimized for gets overwritten.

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
changed.g = 1;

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

// Change and overwrite unrelated properties.
changed.g = 3;
// TODO(mslekova): Track only properties we've optimized for.
// Object.defineProperty(changed, 'some_prop', { value: 'some_value' });
result = test();
assertEquals(7, result);
assertOptimized(test);

// Overwrite the property we've optimized for.
Object.defineProperty(changed, 'nodeType', { value: '_overwritten'} );
result = test();
assertEquals('6_overwritten', result);
assertUnoptimized(test);
