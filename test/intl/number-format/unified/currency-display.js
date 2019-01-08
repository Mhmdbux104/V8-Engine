// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

const validCurrencyDisplay = [
    "name",
    "code",
    "symbol",
    "narrow-symbol",  // new
];

for (const currencyDisplay of validCurrencyDisplay) {
  let resolved = new Intl.NumberFormat("en",
      {style: 'currency', currency: "TWD", currencyDisplay}).resolvedOptions();
  assertEquals('currency', resolved.style);
  assertEquals(currencyDisplay, resolved.currencyDisplay);
}
