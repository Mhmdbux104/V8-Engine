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
    "1",
    "en",
    "12",
    "TWD",
    "123",
    "1234",
    "Lat1",
    "abcde",
];
let validCodes = [
    "Latn",
    "latn",
    "lATN",
    "Arab",
    "Hant",
    "XYZw",
];

for (locales of validLocales) {
  // Check valid styles create successfully.
  for (style of validStyles) {
    let dn = new Intl.DisplayNames(locales, {style, type: "script"});
    for (code of invalidCodes) {
      assertThrows(() => dn.of(code), RangeError);
    }
    for (code of validCodes) {
      assertDoesNotThrow(() => dn.of(code), code);
    }
  }
}
