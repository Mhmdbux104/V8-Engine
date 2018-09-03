// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test spreading of holey arrays. Holes should be replaced with undefined.

var a = [, 2];

assertEquals([, 2], [...a]);
assertNotEquals(undefined, Object.getOwnPropertyDescriptor([...a], 0));
assertNotEquals(undefined, Object.getOwnPropertyDescriptor([2, ...a], 1));


class MyArray1 extends Array {
  constructor(a) {
    super(...a);
  }
}
var myarr1 = new MyArray1(a);
assertEquals(undefined, myarr1[0]);
assertNotEquals(undefined, Object.getOwnPropertyDescriptor(myarr1, 0));


class MyArray2 extends Array {
  constructor(a) {
    super(2, ...a);
  }
}
var myarr2 = new MyArray2(a);
assertEquals(undefined, myarr2[1]);
assertNotEquals(undefined, Object.getOwnPropertyDescriptor(myarr2, 1));


function foo0() { return Object.getOwnPropertyDescriptor(arguments, 0); }
assertNotEquals(undefined, foo0(...a));

function foo1() { return Object.getOwnPropertyDescriptor(arguments, 1); }
assertNotEquals(undefined, foo1(2, ...a));
