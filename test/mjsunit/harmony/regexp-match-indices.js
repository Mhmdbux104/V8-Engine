// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// indices are relative to start of the input string:
const re1 = /a+(?<Z>z)?/;
const s1 = "xaaaz";
const m1 = re1.exec(s1);

// First match
assertEquals(m1.indices[0], [1, 5]);
assertEquals(s1.slice(...m1.indices[0]), "aaaz");

// Second match
assertEquals(m1.indices[1], [4, 5]);
assertEquals(s1.slice(...m1.indices[1]), "z");

// Named capture
assertEquals(Object.keys(m1.indices.groups), ["Z"])
assertEquals(m1.indices.groups["Z"], [4, 5]);
assertEquals(s1.slice(...m1.indices.groups["Z"]), "z");

// capture groups that are not matched return `undefined`
const m2 = re1.exec("xaaay");
assertEquals(m1.indices[0], [1, 5]);
assertEquals(m2.indices[1], undefined);
assertEquals(m2.indices.groups["Z"], undefined);

// two capture groups
const re2 = /a+(?<A>zz)?(?<B>ii)?/;
const m3 = re2.exec("xaaazzii");

assertEquals(Object.keys(m3.indices.groups), ["A", "B"]);
assertEquals(m3.indices[0], [1, 8]);
assertEquals(m3.indices[1], [4, 6]);
assertEquals(m3.indices[2], [6, 8]);
assertEquals(m3.indices.groups["A"], [4, 6]);
assertEquals(m3.indices.groups["B"], [6, 8]);

// no capture groups
const re3 = /a+/;
const m4 = re3.exec("xaaazzii");

assertEquals(m4.indices[0], [1, 4]);
assertEquals(m4.groups, undefined);
