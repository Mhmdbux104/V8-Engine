// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Based on https://www.ecma-international.org/ecma-402/#table-numbering-system-digits
let numberingSystems = [
  "arab", // U+0660 to U+0669
  "arabext", // U+06F0 to U+06F9
  "bali", // U+1B50 to U+1B59
  "beng", // U+09E6 to U+09EF
  "deva", // U+0966 to U+096F
  "fullwide", // U+FF10 to U+FF19
  "gujr", // U+0AE6 to U+0AEF
  "guru", // U+0A66 to U+0A6F
  "hanidec", // U+3007, U+4E00, U+4E8C, U+4E09, U+56DB, U+4E94, U+516D, U+4E03, U+516B, U+4E5D
  "khmr", // U+17E0 to U+17E9
  "knda", // U+0CE6 to U+0CEF
  "laoo", // U+0ED0 to U+0ED9
  "latn", // U+0030 to U+0039
  "limb", // U+1946 to U+194F
  "mlym", // U+0D66 to U+0D6F
  "mong", // U+1810 to U+1819
  "mymr", // U+1040 to U+1049
  "orya", // U+0B66 to U+0B6F
  "tamldec", // U+0BE6 to U+0BEF
  "telu", // U+0C66 to U+0C6F
  "thai", // U+0E50 to U+0E59
  "tibt", // U+0F20 to U+0F29
];

for (numberingSystem of numberingSystems) {
  let byLocale = new Intl.RelativeTimeFormat("en-u-nu-" + numberingSystem);
  let byOptions = new Intl.RelativeTimeFormat("en", { numberingSystem });

  // Check the numberingSystem in the resolvedOptions matched.
  assertEquals(numberingSystem,
               byOptions.resolvedOptions().numberingSystem);
  assertEquals(byLocale.resolvedOptions().numberingSystem,
               byOptions.resolvedOptions().numberingSystem);

  // Check the formatted result are the same as if creating by using -u-nu- in
  // locale.
  assertEquals(byLocale.format(123, "day"), byOptions.format(123, "day"));
}
