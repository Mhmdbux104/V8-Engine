// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// MODULE

import * as ns from "./modules-namespace-forin.js";

export let b = 42

let threw = false;
try {
  for (let p in ns) {};
} catch(e) {
  threw = true;
  assertInstanceof(e, ReferenceError);
}
assertTrue(threw);

export let a = 43;

let i = 0;
for (let p in ns) {
  assertEquals(i == 0 ? "a" : "b", p);
  i++
}
assertEquals(i, 2);
