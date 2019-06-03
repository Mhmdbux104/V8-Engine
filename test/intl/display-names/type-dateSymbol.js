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
    "Sunday",
    "Sun",
    "sun",
    "January",
    "JANUARY",
    "JAN",
    "zone",
];
let validCodes = [
    "sunday",
    "monday",
    "tuesday",
    "wednesday",
    "thursday",
    "friday",
    "saturday",
    "january",
    "february",
    "march",
    "april",
    "may",
    "june",
    "july",
    "august",
    "september",
    "october",
    "november",
    "december",
    "q1",
    "q2",
    "q3",
    "q4",
    "am",
    "pm",
];

for (locales of validLocales) {
  // Check valid styles create successfully.
  for (style of validStyles) {
    let dn = new Intl.DisplayNames(locales, {style, type: "dateSymbol"});
    for (code of invalidCodes) {
      assertThrows(() => dn.of(code), RangeError);
    }
    for (code of validCodes) {
      assertDoesNotThrow(() => dn.of(code), code);
    }
  }
}
