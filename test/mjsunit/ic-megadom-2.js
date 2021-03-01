// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --enable-mega-dom-ic

function load(obj) {
  return obj.nodeType;
}

var a = new Div();
var b = new Div();
b.b = 1;

var c = new Div();
c.c = 1;

var d = new Div();
d.d = 1;

var e = new Div();
e.e = 1;

var f = new Div();
f.f = 1;

const objs = [
  a, b, c, d, e, f
];


let result = 0;
for (let i = 0; i < objs.length; i++) {
  result += load(objs[i]);
}

assertEquals(load({}), undefined)
