// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The expected token:
const T = 'expected';

// The unexpected token:
const T2 = 'unexpected';

function test(creator, getter, setter) {
  // Warm up the function so there's feedback.
  for (let i = 0; i < 10; i++) {
    creator();
  }

  const o1 = creator();
  assertEquals(T, getter(o1));

  // Test that we did a deep copy by setting a field in o1, creating another
  // object, and asserting that it got a fresh copy of the data.
  setter(o1);
  assertNotEquals(T, getter(o1));

  const o2 = creator();
  assertEquals(T, getter(o2));
}

// Shallow array:
test(() => { return [T, 2, 3]; }, (o) => o[0], (o) => o[0] = T2);

// Shallow object:
test(() => { return {a: 1, b: T}; }, (o) => o.b, (o) => o.b = T2);

// Shallow object in array:
test(() => { return [0, {a: 10, b: T, c: 20 }, 1]; },
     (o) => o[1].b, (o) => o[1].b = T2);

// Nested array:
test(() => { return [0, 0, [1, 2, 3, T]]; },
     (o) => o[2][3], (o) => o[2][3] = T2);

// Array containing an object containing an array:
test(() => { return [{a: [1, 2, T]}]; },
     (o) => o[0].a[2], (o) => o[0].a[2] = T2);

// Object containing both properties and elements in array:
test(() => { return {a: [1, 2, T], 0: 3}; },
     (o) => o.a[2], (o) => o.a[2] = T2);

test(() => { return {0: 3, a: [1, 2, T]}; },
     (o) => o.a[2], (o) => o.a[2] = T2);

test(() => { return {0: [1, 2, T], a: 3}; },
     (o) => o[0][2], (o) => o[0][2] = T2);

test(() => { return {a: 3, 0: [1, 2, T]}; },
     (o) => o[0][2], (o) => o[0][2] = T2);

// Deep object:
test(() => { return {a: {b: {c: T}}}; },
     (o) => o.a.b.c, (o) => o.a.b.c = T2);


/*

function foo() {
  //let x = [{a : 1}, [1, 2, [0, 0, 0, 0]], [4, 5]];
  //let x = [1, 2, 3];
  //let x = {a: 1, b: []};
  //let x = {a: 1, b: 0};
  //let x = [{a: [1, 2, 3]}, [4, 5]];
  //let x = [{a: 1, b: {c: 2}}];
  //let x = {a: {b: 1, c: [1, 2]}};
  //let x = [1, 2, [3, 4]];
  //let x = [{a: 1, b: [{c: 2}, 0, 0, 0]}];
  //let x = [1, 2, {a: 0}, [3, 4], {b: 0}];
  // {a: 0} associated to the main allocation site, {b: 0} associated to the subarray allocation site.

  // Which allocation sites are the arrays associated with? Does the order matter?
  // let x = {a: 0, b: [1, 2], 0: [3]};
  // let x = {a: 0, 0: [3], b: [1, 2]};
  // -> first in-object properties, then elements
  //let x = [{a: 0, b: [1, 2], 0: [3]}];
  let x = [{0: 999}];
  // How to test that the boilerplates are handled correctly?

  return x;
}
%PrepareFunctionForOptimization(foo);
foo();

foo();
foo();
foo();
print("Now the actual test");
let first = foo();
%DebugPrint(first);

//%SystemBreak();
/*
print(first[0].a);
first[0].a = 3;

let second = foo();

print(second[0].a);
//foo();

*/
