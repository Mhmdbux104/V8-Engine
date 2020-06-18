// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test in sr-ME locale, we consistently use Cyrillic or Latin for both
// month and TimeZoneName.
let latinRE = /^[\p{Script=Latin}\.\d ]+$/u;
let cyrillicRE = /^[\p{Script=Cyrillic}\.\d ]+$/u;

let d = new Date();
let locale = "sr-ME";
let srMETimeZone = new Intl.DateTimeFormat(locale, {timeZoneName: "long"});
let srMEMonth = new Intl.DateTimeFormat(locale, {month: "long"});

// Either both month and timezone are in Cyrillic
assertEquals(cyrillicRE.test(srMETimeZone.format(d)), cyrillicRE.test(srMEMonth.format(d)));
// or both are in Latin script (if we filter out the "sr-ME" data)
assertEquals(latinRE.test(srMETimeZone.format(d)), latinRE.test(srMEMonth.format(d)));
