// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Basic sanity checks.
assertTrue(true ?? false);
assertFalse(false ?? true);
assertTrue(undefined ?? true);
assertTrue(null ?? true);
assertEquals([] ?? true, []);

// Chaining nullish.
assertTrue(null ?? null ?? true);
assertEquals(null ?? null ?? 1 ?? null, 1);

// Short circuit.
let ran = false;
let never_ran = () => { ran = true; }
let value = true ?? never_ran();
assertTrue(value);
assertFalse(ran);

// Precedence.
assertTrue(false || null ?? true);
assertTrue(true || null ?? null);
assertTrue(false || null ?? null || true);
assertEquals(false || null ?? true && 1, 1);
assertTrue(null ?? true ? true : false);
