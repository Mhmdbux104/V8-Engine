// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Uppercase of ſ U+017F LATIN SMALL LETTER LONG S is
// 'S' U+0053 LATIN CAPITAL LETTER S. But ECMA262
// #sec-runtime-semantics-canonicalize-ch
// 21.2.2.8.2 Runtime Semantics: Canonicalize ( ch )
// stated:
// "
// b. Let s be the String value consisting of the single code unit ch.
// c. Let u be the same result produced as if by performing the algorithm for
//    String.prototype.toUpperCase using s as the this value.
// d. Assert: u is a String value.
// e. If u does not consist of a single code unit, return ch.
// f. Let cu be u's single code unit element.
// g. If the numeric value of ch ≥ 128 and the numeric value of cu < 128, return
//    ch.
// h. Return cu.
// "
// In the case of ch = U+017F, cu is 0053 after step f. Therefore, 0x017F will
// be returned by Canonicalize and /ſ/i should only match ſ but not 'S' nor 's'.

assertEquals(false, /ſ/i.test('ſ'.toUpperCase()));
assertEquals(false, /ſ/i.test('ſ'.toUpperCase()[0]));
assertEquals(false, /ſ/i.test('S'));
assertEquals(false, /ſ/i.test('s'));

assertEquals(false, /[\W]/i.test('ſ'.toUpperCase()));
assertEquals(false, /[\W]/i.test('ſ'.toUpperCase()[0]));

assertEquals(false, /[\u00a0-\u0200]/i.test('ſ'.toUpperCase()));
assertEquals(false, /[\u00a0-\u0200]/i.test('ſ'.toUpperCase()[0]));

assertEquals(false, /[ſ]/i.test('ſ'.toUpperCase()));
assertEquals(false, /[ſ]/i.test('ſ'.toUpperCase()[0]));
