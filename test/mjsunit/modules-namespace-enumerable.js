// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// MODULE

import * as ns from "./modules-namespace-forin.js";


// There are two exports, a and b (both let-declared).  Variable a is
// initialized AFTER the first set of tests ran (see below).
export let b = 42;


let threw = false;
try {
  for (let p in ns) {};
} catch(e) {
  threw = true;
  assertInstanceof(e, ReferenceError);
}
assertTrue(threw);

threw = false;
try {
  Object.keys(ns);
} catch(e) {
  threw = true;
  assertInstanceof(e, ReferenceError);
}
assertTrue(threw);

threw = false;
try {
  Object.prototype.propertyIsEnumerable.call(ns, 'a');
} catch(e) {
  threw = true;
  assertInstanceof(e, ReferenceError);
}
assertTrue(threw);

assertTrue(Object.prototype.propertyIsEnumerable.call(ns, 'b'));
assertEquals(["a", "b"], Object.getOwnPropertyNames(ns));
assertEquals([Symbol.toStringTag], Object.getOwnPropertySymbols(ns));
assertEquals(["a", "b", Symbol.toStringTag], Reflect.ownKeys(ns));


// Variable a is initialized here.
export let a = 43;


let i = 0;
for (let p in ns) {
  assertEquals(i == 0 ? "a" : "b", p);
  i++
}
assertEquals(i, 2);

assertEquals(["a", "b"], Object.keys(ns));
assertTrue(Object.prototype.propertyIsEnumerable.call(ns, 'a'));
assertTrue(Object.prototype.propertyIsEnumerable.call(ns, 'b'));
assertEquals(["a", "b"], Object.getOwnPropertyNames(ns));
assertEquals([Symbol.toStringTag], Object.getOwnPropertySymbols(ns));
assertEquals(["a", "b", Symbol.toStringTag], Reflect.ownKeys(ns));
