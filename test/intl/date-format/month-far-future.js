// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test for crbug.com/801602 . Expected month display names for each
// calendar are not normative, but rather ICU-specific.

var locales_n_months = [
    ["en-u-ca-gregori", "December"],
    ["fa-u-ca-persian", "اسفند"],
    ["ar-u-ca-islamic-civil", "جمادى الآخرة"],
    ["ar-u-ca-islamic-umalqura", "جمادى الآخرة"],
    ["ar-u-ca-islamic-tbla",  "جمادى الآخرة"],
    ["ar-u-ca-islamic-rgsa", "رمضان"],
    ["he-u-ca-hebrew", "טבת"],
    ["zh-u-ca-chinese", "十月"],
    ["ko-u-ca-dangi", "10월"],
    ["ja-u-ca-japanese", "12月"],
    ["am-u-ca-ethiopic", "ሚያዝያ"],
    ["am-u-ca-ethioaa", "ሚያዝያ"],
    ["hi-u-ca-indian", "अग्रहायण"],
    ["th-u-ca-buddhist", "ธันวาคม"],
];

var hugeNum = 1.7976931348623157e+308;

locales_n_months.forEach(function(loc_n_month) {
  var df = new Intl.DateTimeFormat(loc_n_month[0], {month: "long"});
  assertEquals(loc_n_month[1], df.format(hugeNum));
}
);
