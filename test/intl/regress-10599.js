// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test in sr-ME locale, we consistently use Latin for both month and
// TimeZoneName.
let someCyrillicRE = /\p{Script=Cyrillic}/u;
let someLatinRE = /\p{Script=Latin}/u;
let allLatinRE = /^[\p{Script=Latin}\.\d ]+$/u;
let allCyrillicRE = /^[\p{Script=Cyrillic}\.\d ]+$/u;

let d = new Date();
let locale = "sr-ME";
let srMETimeZone = new Intl.DateTimeFormat("sr-ME", {timeZoneName: "long"});
let srMEMonth = new Intl.DateTimeFormat("sr-ME", {month: "long"});
let srTimeZone = new Intl.DateTimeFormat("sr", {timeZoneName: "long"});
let srMonth = new Intl.DateTimeFormat("sr", {month: "long"});

// sr-RE should have both in Latin
assertTrue(allLatinRE.test(srMETimeZone.format(d)));
assertTrue(allLatinRE.test(srMEMonth.format(d)));
assertFalse(someCyrillicRE.test(srMETimeZone.format(d)));
assertFalse(someCyrillicRE.test(srMEMonth.format(d)));

// sr-RE should have both in Cyrillic
assertTrue(allCyrillicRE.test(srTimeZone.format(d)));
assertTrue(allCyrillicRE.test(srMonth.format(d)));
assertFalse(someLatinRE.test(srTimeZone.format(d)));
assertFalse(someLatinRE.test(srMonth.format(d)));
