// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

const validCurrencySign = [
    "standard",
    "accounting",
];

for (const currencySign of validCurrencySign) {
  let resolved = new Intl.NumberFormat("en",
      {style: 'currency', currency: "TWD", currencySign}).resolvedOptions();
  assertEquals('currency', resolved.style);
  assertEquals(currencySign, resolved.currencySign);
}
