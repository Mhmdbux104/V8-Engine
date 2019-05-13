// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-display-names

// DisplayNames constructor can't be called as function.
assertThrows(() => Intl.DisplayNames(['sr']), TypeError);

// Invalid locale string.
assertThrows(() => new Intl.DisplayNames(['abcdefghi']), RangeError);

let validLocales = [
    ['sr'],
    [],
    ['fr', 'ar'],
    {0: 'ja', 1:'fr'},
    {1: 'ja', 2:'fr'},
    undefined,
];

let validTypes = [
    "language",
    "region",
    "script",
    "currency",
    "dateField",
    "dateSymbol",
];

let invalidTypes = [
    "timezone",
];

let validStyles = [
    "narrow",
    "short",
    "long",
];

let invalidStyles = [
    "full",
    "compact",
];

for (locales of validLocales) {
  assertDoesNotThrow(() => new Intl.DisplayNames(locales));
  assertDoesNotThrow(() => new Intl.DisplayNames(locales, {}));
  // Check valid styles create successfully.
  for (style of validStyles) {
    assertDoesNotThrow(() => new Intl.DisplayNames(locales, {style}));
  }
  // Check valid types create successfully.
  for (type of validTypes) {
    assertDoesNotThrow(() => new Intl.DisplayNames(locales, {type}));
    for (style of validStyles) {
      assertDoesNotThrow(() => new Intl.DisplayNames(locales, {style, type}));
    }
  }
  // Check invalid styles throw exception.
  for (style of invalidStyles) {
    assertThrows(() => Intl.DisplayNames(locales, {style}), TypeError);
  }
  // Check invalid types throw exception.
  for (type of invalidTypes) {
    assertThrows(() => Intl.DisplayNames(locales, {type}), TypeError);
  }
}
