// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The expected token:
const T = 'expected';

// The unexpected token:
const T2 = 'unexpected';

function test(creator, getter, setter, expectedToken = T) {
  // Warm up the function so there's feedback.
  for (let i = 0; i < 10; i++) {
    creator();
  }

  const o1 = creator();
  assertEquals(expectedToken, getter(o1));

  // Test that we did a deep copy by setting a field in o1, creating another
  // object, and asserting that it got a fresh copy of the data.
  setter(o1);
  assertNotEquals(expectedToken, getter(o1));

  const o2 = creator();
  assertEquals(expectedToken, getter(o2));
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

// Object and arrays as siblings. Interestingly, {a: 1} uses the AllocationSite
// of the main array, but {b: 2} uses the AllocationSite of [3, 4].
test(() => { return [1, 2, {a: T}, [3, 4], {b: 2}]; },
     (o) => o[2].a, (o) => o[2].a = T2);

test(() => { return [1, 2, {a: 1}, [3, 4], {b: T}]; },
     (o) => o[4].b, (o) => o[4].b = T2);

// Object with HeapNumbers in array:
test(() => { return [{a: 3.14159}] },
     (o) => o[0].a, (o) => o[0].a = T2, 3.14159);

// Empty array in array:
test(() => { return [[]]; }, (o) => o[0], (o) => o[0] = T2, []);

// Empty array in object:
test(() => { return [{a: []}]; }, (o) => o[0].a, (o) => o[0].a = T2, []);

// Empty object in array:
test(() => { return [{}]; }, (o) => o[0], (o) => o[0] = T2, {});
