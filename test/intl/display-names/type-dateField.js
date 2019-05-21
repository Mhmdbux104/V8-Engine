// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-display-names

let validLocales = [
    ['sr'],
    [],
    ['fr', 'ar'],
    {0: 'ja', 1:'fr'},
    {1: 'ja', 2:'fr'},
    undefined,
];

let validStyles = [
    "narrow",
    "short",
    "long",
];

let invalidCodes = [
    "a",
    "123",
    "Latn",
    "Year",
    "YEAR",
    "sun",
    "Sunday",
    "dayperiod",
];
let validCodes = [
    "era",
    "year",
    "quarter",
    "month",
    "weekOfYear",
    "weekday",
    "day",
    "dayPeriod",
    "hour",
    "minute",
    "second",
    "zone",
];

for (locales of validLocales) {
  // Check valid styles create successfully.
  for (style of validStyles) {
    let dn = new Intl.DisplayNames(locales, {style, type: "dateField"});
    for (code of invalidCodes) {
      assertThrows(() => dn.of(code), RangeError);
    }
    for (code of validCodes) {
      assertDoesNotThrow(() => dn.of(code), code);
    }
  }
}
